#include "games/vivid_wave/song_wheel.h"

#include "core/lobby_songs.h"
#include "core/memory.h"
#include "features/system_sound.h"
#include "games/vivid_wave/scene_ids.h"
#include "games/vivid_wave/system_sounds.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <format>
#include <utility>

namespace dilemma::vivid_wave::song_wheel {

namespace {

constexpr CodeSite knob_ticks_tested{0x554068, {0x45, 0x85, 0xE4, 0x0F, 0x84}};
constexpr CodeSite cursor_moves{0x55419D, {0x45, 0x33, 0xC9, 0x45, 0x0F}};
constexpr CodeSite folder_opened{0x553524, {0x45, 0x33, 0xC9, 0x84, 0xC9}};

constexpr game::Function<bool (*)(std::uintptr_t)> list_idle{0x4335B0};
constexpr game::Function<int (*)(int)> folder_kind{0x5E1ED0};
constexpr game::Function<bool (*)(std::uint32_t, std::uint32_t)> difficulty_playable{0x5E1310};
constexpr game::Function<std::uintptr_t (*)(std::uintptr_t, std::uintptr_t)> copy_entry{0x8D600};
constexpr game::Function<bool (*)(std::uintptr_t)> open_folder_at_cursor{0x432770};

namespace CMusicSelectScene {
constexpr Field<std::uintptr_t> music_list{0x168};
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

constexpr std::uint32_t song_limit = 2048;

using OpenCharts = std::array<bool, dilemma::sub_screen::most_charts>;

safetyhook::MidHook g_knob_ticks_hook;
Chooser g_chooser = nullptr;
std::optional<std::uint32_t> g_song_asked;
dilemma::sub_screen::SongChoice g_choice;
bool g_charts_wanted = false;

OpenCharts open_charts(std::uint32_t song)
{
    OpenCharts playable{};
    for (std::uint32_t difficulty = 0; difficulty < playable.size(); ++difficulty) {
        playable.at(difficulty) = difficulty_playable.get()(song, difficulty);
    }
    return playable;
}

void note_playable_charts()
{
    for (std::uint32_t song = 1; song < song_limit; ++song) {
        const OpenCharts playable = open_charts(song);
        for (std::size_t chart = 0; chart < playable.size(); ++chart) {
            g_choice.playable.at(chart).set(song, playable.at(chart));
        }
    }
}

void remember_choice(std::uintptr_t list)
{
    if (std::exchange(g_charts_wanted, false)) {
        note_playable_charts();
    }
    g_choice.difficulty = CMusicList::player_difficulty.get(list);
}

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

void jump_in_list(safetyhook::Context& ctx, std::uintptr_t list, std::size_t position)
{
    if (CMusicList::cursor.get(list) == no_cursor && position != 0) {
        CMusicList::cursor.set(list, 0);
    }
    game_log::write(std::format("songs: jump to position {}", position));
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
    game_log::write(std::format("songs: open the ALL folder on song {}", song));
    ctx.rcx = 1;
    ctx.rip = game::address(folder_opened.rva);
    return true;
}

void go_to_song(safetyhook::Context& ctx, std::uintptr_t list, std::uint32_t song)
{
    const std::vector<std::uint32_t> songs = shown_songs(list);
    const auto found = std::ranges::find(songs, song);
    if (found != songs.end()) {
        jump_in_list(ctx, list, static_cast<std::size_t>(found - songs.begin()));
        return;
    }
    if (!open_folder_on(ctx, list, song)) {
        game_log::write(std::format("songs: song {} is not on the music select", song));
        system_sound::play(system_sounds, &system_sound::Layout::refused);
    }
}

void on_knob_ticks_tested(safetyhook::Context& ctx)
{
    const std::uintptr_t list = CMusicSelectScene::music_list.get(ctx.rdi);
    remember_choice(list);
    if (static_cast<std::uint32_t>(ctx.r12) != 0 || !list_idle.get()(list)) {
        return;
    }
    std::optional<std::uint32_t> song = std::exchange(g_song_asked, std::nullopt);
    if (!song && g_chooser != nullptr) {
        song = g_chooser(list);
    }
    if (song) {
        go_to_song(ctx, list, *song);
    }
}

}

bool install()
{
    if (g_knob_ticks_hook) {
        return true;
    }
    if (!game::matches(cursor_moves) || !game::matches(folder_opened)) {
        return false;
    }
    g_knob_ticks_hook = game::mid_hook_at(knob_ticks_tested, on_knob_ticks_tested);
    return static_cast<bool>(g_knob_ticks_hook);
}

void jump_when_asked_by(Chooser chooser)
{
    g_chooser = chooser;
}

void jump_to_song(std::size_t song)
{
    g_song_asked = static_cast<std::uint32_t>(song);
}

const dilemma::sub_screen::SongChoice& song_choice()
{
    if (scene_id::current.get() != scene_id::music_select) {
        g_charts_wanted = true;
        g_song_asked.reset();
    }
    return g_choice;
}

std::optional<std::size_t> difficulty_in_list(std::uint32_t song, std::uint32_t wanted)
{
    return listed_difficulty(wanted, open_charts(song));
}

std::uint32_t player_difficulty(std::uintptr_t list)
{
    return CMusicList::player_difficulty.get(list);
}

std::optional<std::size_t> cursor(std::uintptr_t list)
{
    const std::int32_t at = CMusicList::cursor.get(list);
    return at < 0 || std::cmp_greater_equal(at, entries_of(list).size()) ? std::nullopt
                                                                         : std::optional{static_cast<std::size_t>(at)};
}

bool lists_songs(std::uintptr_t list)
{
    return folder_kind.get()(CMusicList::open_folder.get(list)) <= last_kind_with_songs;
}

std::vector<std::uint32_t> shown_songs(std::uintptr_t list)
{
    if (!lists_songs(list)) {
        return {};
    }
    const std::vector<std::uintptr_t> entries = entries_of(list);
    std::vector<std::uint32_t> songs(entries.size());
    std::ranges::transform(entries, songs.begin(), song_of);
    return songs;
}

}
