#include "games/infinite_infection/lobby_jump.h"

#include "core/lobby_songs.h"
#include "hook/game_log.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <utility>
#include <vector>

namespace dilemma::infinite_infection::lobby_jump {

namespace {

constexpr CodeSite selecting_knob_ticks{0xA57B8, {0x83, 0xC4, 0x0C, 0x8B, 0xF8}};
constexpr CodeSite selecting_cursor_step{0xA587C, {0x8B, 0x54, 0x24, 0x18, 0x8B}};
constexpr CodeSite selecting_cursor_stepped{0xA58AA, {0x8B, 0x85, 0xD8, 0x00, 0x00}};
constexpr std::uintptr_t button_pressed_rva = 0x1FF40;
constexpr std::uintptr_t genre_tab_kind_rva = 0x4AB50;
constexpr std::uintptr_t default_sound_settings_rva = 0x25B0;
constexpr std::uintptr_t snd_play_rva = 0xD4050;
constexpr game::Global<std::uintptr_t> matching_target_list{0x51B2E74};

namespace cMusicSelectScene {
constexpr Field<std::uintptr_t> music_list{0xD8};
constexpr Field<std::uintptr_t> genre_tabs{0xE0};
}

namespace cMusicList {
constexpr Field<std::uintptr_t> entries_begin{0xA4};
constexpr Field<std::uintptr_t> entries_end{0xA8};
constexpr Field<std::int32_t> cursor{0xB0};
constexpr Field<std::int32_t> view_row{0xD4};
constexpr std::uintptr_t entry_size = 8;
constexpr std::size_t grid_columns = 3;
constexpr std::size_t grid_minimum = 10;
}

namespace music_entry {
constexpr Field<std::uint32_t> music_id{0x00};
}

namespace cMusicMatchingTargetList {
constexpr Field<std::uintptr_t> head{0x50};
}

namespace list_node {
constexpr Field<std::uintptr_t> next{0x00};
constexpr Field<std::uint32_t> music_id{0x08};
}

namespace selecting_stack {
constexpr Field<std::uint32_t> page_step{0x18};
}

constexpr int blaster_tab = 1;
constexpr int bt_d = 7;
constexpr int system_sound_bank = 3;
constexpr int wrong_pin_sound = 0x0E;

using ButtonPressedFn = std::uint8_t(__cdecl*)(int button);
using DefaultSoundSettingsFn = std::uintptr_t(__cdecl*)();

safetyhook::MidHook g_knob_ticks_hook;
safetyhook::MidHook g_cursor_step_hook;
safetyhook::MidHook g_cursor_stepped_hook;
std::optional<std::size_t> g_jump_target;

bool lobby_button_pressed()
{
    return function_at<ButtonPressedFn>(game::address(button_pressed_rva))(bt_d) != 0;
}

bool on_blaster_tab(std::uintptr_t scene)
{
    const std::uintptr_t tabs = cMusicSelectScene::genre_tabs.get(scene);
    return register_calls::eax_of_eax_call(game::address(genre_tab_kind_rva), tabs) == blaster_tab;
}

void play_error_beep()
{
    const std::uintptr_t settings = function_at<DefaultSoundSettingsFn>(game::address(default_sound_settings_rva))();
    const register_calls::EaxEcxCall call{.eax = wrong_pin_sound, .ecx = system_sound_bank, .first = settings};
    static_cast<void>(register_calls::al_of_eax_ecx_call(game::address(snd_play_rva), call));
}

std::vector<std::uint32_t> list_songs(std::uintptr_t music_list)
{
    const std::uintptr_t begin = cMusicList::entries_begin.get(music_list);
    const std::uintptr_t end = cMusicList::entries_end.get(music_list);
    std::vector<std::uint32_t> songs;
    for (std::uintptr_t entry = begin; entry < end; entry += cMusicList::entry_size) {
        songs.push_back(music_entry::music_id.get(entry));
    }
    return songs;
}

std::vector<std::uint8_t> lobby_flags(std::uint32_t highest_song)
{
    std::vector<std::uint8_t> flags(static_cast<std::size_t>(highest_song) + 1, 0);
    const std::uintptr_t targets = matching_target_list.get();
    if (targets == 0) {
        return flags;
    }
    const std::uintptr_t head = cMusicMatchingTargetList::head.get(targets);
    for (std::uintptr_t node = list_node::next.get(head); node != head; node = list_node::next.get(node)) {
        const std::uint32_t song = list_node::music_id.get(node);
        if (song < flags.size()) {
            flags[song] = 1;
        }
    }
    return flags;
}

std::optional<std::size_t> next_lobby(std::uintptr_t music_list)
{
    const std::vector<std::uint32_t> songs = list_songs(music_list);
    const std::int32_t cursor = cMusicList::cursor.get(music_list);
    if (songs.empty() || cursor < 0 || std::cmp_greater_equal(cursor, songs.size())) {
        return std::nullopt;
    }
    const std::vector<std::uint8_t> lobbies = lobby_flags(std::ranges::max(songs));
    return next_lobby_position(songs, lobbies, static_cast<std::size_t>(cursor));
}

void on_knob_ticks(safetyhook::Context& ctx)
{
    g_jump_target.reset();
    const std::uintptr_t scene = ctx.ebp;
    if (ctx.eax != 0 || !lobby_button_pressed() || on_blaster_tab(scene)) {
        return;
    }
    const std::uintptr_t music_list = cMusicSelectScene::music_list.get(scene);
    const std::optional<std::size_t> target = next_lobby(music_list);
    if (!target) {
        game_log::write("lobbies: no song has a lobby");
        play_error_beep();
        return;
    }
    game_log::write(std::format("lobbies: jump to position {}", *target));
    g_jump_target = target;
    ctx.eax = static_cast<std::uintptr_t>(static_cast<std::int32_t>(*target) - cMusicList::cursor.get(music_list));
}

void on_cursor_step(safetyhook::Context& ctx)
{
    if (g_jump_target) {
        selecting_stack::page_step.set(ctx.esp, 0);
    }
}

void on_cursor_stepped(safetyhook::Context& ctx)
{
    if (!g_jump_target) {
        return;
    }
    const std::uintptr_t music_list = cMusicSelectScene::music_list.get(ctx.ebp);
    if (list_songs(music_list).size() >= cMusicList::grid_minimum) {
        const auto row = static_cast<std::size_t>(cMusicList::cursor.get(music_list)) / cMusicList::grid_columns;
        cMusicList::view_row.set(music_list, static_cast<std::int32_t>(row));
    }
    g_jump_target.reset();
}

}

bool install()
{
    g_knob_ticks_hook = game::mid_hook_at(selecting_knob_ticks, on_knob_ticks);
    g_cursor_step_hook = game::mid_hook_at(selecting_cursor_step, on_cursor_step);
    g_cursor_stepped_hook = game::mid_hook_at(selecting_cursor_stepped, on_cursor_stepped);
    return g_knob_ticks_hook && g_cursor_step_hook && g_cursor_stepped_hook;
}

}
