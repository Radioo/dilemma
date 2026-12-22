#include "games/vivid_wave/lobby_jump.h"

#include "core/lobby_songs.h"
#include "core/memory.h"
#include "games/vivid_wave/code_hooks.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace dilemma::vivid_wave::lobby_jump {

namespace {

constexpr CodeSite knob_ticks_tested{0x554068, {0x45, 0x85, 0xE4, 0x0F, 0x84}};
constexpr CodeSite cursor_moves{0x55419D, {0x45, 0x33, 0xC9, 0x45, 0x0F}};
constexpr CodeSite folder_opened{0x553524, {0x45, 0x33, 0xC9, 0x84, 0xC9}};

constexpr game::Global<std::uintptr_t> matching_target_list{0x886210};
constexpr game::Function<bool (*)(int)> button_pressed{0x40DA80};
constexpr game::Function<bool (*)(std::uintptr_t)> list_idle{0x4335B0};
constexpr game::Function<int (*)(int)> folder_kind{0x5E1ED0};
constexpr game::Function<bool (*)(std::uint32_t, std::uint32_t)> difficulty_playable{0x5E1310};
constexpr game::Function<std::uintptr_t (*)(std::uintptr_t, std::uintptr_t)> copy_entry{0x8D600};
constexpr game::Function<bool (*)(std::uintptr_t)> open_folder_at_cursor{0x432770};
constexpr game::Function<bool (*)(std::uintptr_t, int, int, int)> play_sound{0x637830};

constexpr int bt_d = 7;
constexpr int system_sound_bank = 3;
constexpr int nothing_to_do_sound = 70;
constexpr std::size_t difficulties = 5;

namespace CMusicSelectScene {
constexpr Field<std::uintptr_t> music_list{0x168};
}

namespace CMusicMatchingTargetList {
constexpr Field<std::uintptr_t> head{0x58};
}

namespace list_node {
constexpr Field<std::uintptr_t> next{0x00};
constexpr Field<std::uint32_t> music_id{0x10};
}

namespace CMusicList {
constexpr Field<std::uint32_t> player_difficulty{0x168};
constexpr Field<std::uint32_t> entry_at_cursor{0x170};
constexpr Field<std::uint32_t> wanted_song{0x250};
constexpr Field<std::uint32_t> wanted_difficulty{0x254};
constexpr Field<std::uintptr_t> entries_begin{0x2F0};
constexpr Field<std::uintptr_t> entries_end{0x2F8};
constexpr Field<std::int32_t> cursor{0x308};
constexpr Field<std::int32_t> open_folder{0x30C};
constexpr Field<std::uint64_t> open_folders{0x3D8};
constexpr Field<std::uint8_t> show_songs{0x3E0};
constexpr Field<std::uint8_t> songs_shown{0x3E1};
}

namespace entry {
constexpr std::uintptr_t size = 0xE0;
constexpr Field<std::uint32_t> kind{0x00};
constexpr Field<std::uint32_t> group{0x08};
constexpr Field<std::int32_t> folder{0x70};
constexpr Field<std::uint32_t> music_id{0xC0};
constexpr std::uint32_t song = 0;
constexpr std::uint32_t top_level = 0;
}

constexpr int all_songs = 0;
constexpr int last_kind_with_songs = 14;
constexpr std::int32_t no_cursor = -1;
constexpr std::uint32_t no_song = 0xFFFFFFFF;

safetyhook::MidHook g_knob_ticks_hook;

std::vector<std::uintptr_t> entries_of(std::uintptr_t list)
{
    std::vector<std::uintptr_t> entries;
    for (std::uintptr_t at = CMusicList::entries_begin.get(list); at < CMusicList::entries_end.get(list);
        at += entry::size) {
        entries.push_back(at);
    }
    return entries;
}

std::uint32_t song_of(std::uintptr_t at)
{
    return entry::kind.get(at) == entry::song ? entry::music_id.get(at) : no_song;
}

std::optional<std::size_t> difficulty_in_list(std::uint32_t song, std::uint32_t wanted)
{
    std::array<bool, difficulties> playable{};
    for (std::uint32_t difficulty = 0; difficulty < playable.size(); ++difficulty) {
        playable.at(difficulty) = difficulty_playable.get()(song, difficulty);
    }
    return listed_difficulty(wanted, playable);
}

std::vector<std::uint32_t> playable_lobby_songs(std::uint32_t wanted_difficulty)
{
    std::vector<std::uint32_t> songs;
    const std::uintptr_t targets = matching_target_list.get();
    if (targets == 0) {
        return songs;
    }
    const std::uintptr_t head = CMusicMatchingTargetList::head.get(targets);
    for (std::uintptr_t node = list_node::next.get(head); node != head; node = list_node::next.get(node)) {
        const std::uint32_t song = list_node::music_id.get(node);
        if (difficulty_in_list(song, wanted_difficulty)) {
            songs.push_back(song);
        }
    }
    return songs;
}

LobbyTarget next_lobby_target(std::uintptr_t list)
{
    const std::vector<std::uintptr_t> entries = entries_of(list);
    std::vector<std::uint32_t> songs(entries.size());
    std::ranges::transform(entries, songs.begin(), song_of);
    const std::int32_t cursor = CMusicList::cursor.get(list);
    const bool on_song = cursor >= 0 && std::cmp_less(cursor, songs.size());
    return next_lobby(songs, on_song ? std::optional{static_cast<std::size_t>(cursor)} : std::nullopt,
        playable_lobby_songs(CMusicList::player_difficulty.get(list)));
}

void jump_in_list(safetyhook::Context& ctx, std::uintptr_t list, std::size_t position)
{
    if (CMusicList::cursor.get(list) == no_cursor && position != 0) {
        CMusicList::cursor.set(list, 0);
    }
    game_log::write(std::format("lobbies: jump to position {}", position));
    const std::int32_t ticks = static_cast<std::int32_t>(position) - CMusicList::cursor.get(list);
    ctx.r12 = static_cast<std::uint32_t>(ticks);
    ctx.r11 = 0;
    ctx.rcx = list;
    ctx.rip = game::address(cursor_moves.rva);
}

bool all_songs_folder(std::uintptr_t at)
{
    return entry::kind.get(at) != entry::song && entry::group.get(at) == entry::top_level
        && entry::folder.get(at) == all_songs;
}

bool open_all_songs(std::uintptr_t list)
{
    if (CMusicList::open_folder.get(list) == all_songs && CMusicList::open_folders.get(list) != 0) {
        if (CMusicList::songs_shown.get(list) != 0) {
            return false;
        }
        CMusicList::show_songs.set(list, 1);
        return true;
    }
    const std::vector<std::uintptr_t> entries = entries_of(list);
    const auto folder = std::ranges::find_if(entries, all_songs_folder);
    if (folder == entries.end()) {
        return false;
    }
    copy_entry.get()(CMusicList::entry_at_cursor.at(list), *folder);
    return open_folder_at_cursor.get()(list);
}

bool open_folder_on(safetyhook::Context& ctx, std::uintptr_t list, std::uint32_t song)
{
    const std::optional<std::size_t> difficulty = difficulty_in_list(song, CMusicList::player_difficulty.get(list));
    if (!difficulty || !open_all_songs(list)) {
        return false;
    }
    CMusicList::wanted_song.set(list, song);
    CMusicList::wanted_difficulty.set(list, static_cast<std::uint32_t>(*difficulty));
    game_log::write(std::format("lobbies: open the ALL folder on song {}", song));
    ctx.rcx = 1;
    ctx.rip = game::address(folder_opened.rva);
    return true;
}

void on_knob_ticks_tested(safetyhook::Context& ctx)
{
    const std::uintptr_t list = CMusicSelectScene::music_list.get(ctx.rdi);
    if (static_cast<std::uint32_t>(ctx.r12) != 0 || !button_pressed.get()(bt_d) || !list_idle.get()(list)
        || folder_kind.get()(CMusicList::open_folder.get(list)) > last_kind_with_songs) {
        return;
    }
    const LobbyTarget target = next_lobby_target(list);
    if (const auto* in_list = std::get_if<LobbyInList>(&target)) {
        jump_in_list(ctx, list, in_list->position);
        return;
    }
    const auto* elsewhere = std::get_if<LobbyElsewhere>(&target);
    if (elsewhere == nullptr || !open_folder_on(ctx, list, elsewhere->song)) {
        game_log::write("lobbies: no song has a lobby");
        play_sound.get()(0, system_sound_bank, nothing_to_do_sound, 0);
    }
}

}

bool install()
{
    if (!game::matches(cursor_moves) || !game::matches(folder_opened)) {
        return false;
    }
    g_knob_ticks_hook = game::mid_hook_at(knob_ticks_tested, on_knob_ticks_tested);
    return static_cast<bool>(g_knob_ticks_hook);
}

}
