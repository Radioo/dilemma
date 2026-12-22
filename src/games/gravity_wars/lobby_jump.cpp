#include "games/gravity_wars/lobby_jump.h"

#include "core/lobby_songs.h"
#include "core/ring_view.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/lobby_folders.h"
#include "games/gravity_wars/music_select_layout.h"
#include "hook/game_log.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <utility>
#include <variant>
#include <vector>

namespace dilemma::gravity_wars::lobby_jump {

namespace {

namespace layout = music_select_layout;
namespace music_list = layout::music_list;
namespace selecting_stack = layout::selecting_stack;

constexpr PerEdition<CodeSite> selecting_knob_ticks{
    .gravity_wars{0x13D61C, {0x8B, 0xD8, 0xE8, 0x3D, 0xE0}},
    .heavenly_haven{0x15C0E8, {0x8B, 0xF8, 0xE8, 0x11, 0xD4}},
};
constexpr CodeSite cursor_step_in_gravity_wars{0x13D6F9, {0x8B, 0x54, 0x24, 0x18, 0x52}};
constexpr CodeSite cursor_stepped_in_gravity_wars{0x13D705, {0x84, 0xC0, 0x0F, 0x84, 0x47}};
constexpr CodeSite cursor_step_in_heavenly_haven{0x15C4CA, {0xE8, 0x81, 0x7B, 0xF4, 0xFF}};
constexpr PerEdition<std::uintptr_t> button_pressed_rva{.gravity_wars = 0x41A20, .heavenly_haven = 0x469C0};
constexpr PerEdition<std::uintptr_t> music_table_rva{.gravity_wars = 0x17E710, .heavenly_haven = 0x1B2360};
constexpr PerEdition<std::uintptr_t> music_record_rva{.gravity_wars = 0x1893F0, .heavenly_haven = 0x1C1000};
constexpr PerEdition<std::uintptr_t> difficulty_playable_rva{.gravity_wars = 0x158AA0, .heavenly_haven = 0x17DDC0};
constexpr PerEdition<std::uintptr_t> sound_settings_rva{.gravity_wars = 0x2B00, .heavenly_haven = 0x32D0};
constexpr PerEdition<std::uintptr_t> sound_play_rva{.gravity_wars = 0x1B0AC0, .heavenly_haven = 0x1F3E60};
constexpr PerEdition<game::Global<std::uintptr_t>> matching_target_list{
    .gravity_wars{0x8143C2C}, .heavenly_haven{0x81CCD40}};

namespace CMusicMatchingTargetList {
constexpr Field<std::uintptr_t> head{0x50};
}

namespace list_node {
constexpr Field<std::uintptr_t> next{0x00};
constexpr Field<std::uint32_t> music_id{0x08};
}

namespace music_entry {
constexpr Field<std::uint32_t> music_id{0x00};
}

namespace cursor_step_arguments {
constexpr Field<std::uint32_t> fx_held{0x8};
constexpr Field<std::uint32_t> view_follows{0xC};
}

constexpr std::int32_t no_cursor = -1;
constexpr int bt_d = 7;
constexpr std::uintptr_t system_sound_bank = 3;
constexpr PerEdition<std::uintptr_t> nothing_to_do_sound{.gravity_wars = 0x5A, .heavenly_haven = 0x50};
constexpr std::size_t most_difficulties = 5;
constexpr PerEdition<std::size_t> difficulties{.gravity_wars = 4, .heavenly_haven = most_difficulties};

using ButtonPressedFn = std::uint8_t(__cdecl*)(int button);
using GameObjectFn = std::uintptr_t(__cdecl*)();

safetyhook::MidHook g_knob_ticks_hook;
safetyhook::MidHook g_cursor_step_hook;
safetyhook::MidHook g_cursor_stepped_hook;
std::optional<std::size_t> g_jump_target;

bool lobby_button_pressed()
{
    return function_at<ButtonPressedFn>(game::address(*button_pressed_rva))(bt_d) != 0;
}

void play_error_sound()
{
    const std::uintptr_t settings = function_at<GameObjectFn>(game::address(*sound_settings_rva))();
    const register_calls::RecordedCall call{
        .eax = system_sound_bank, .first = settings, .second = *nothing_to_do_sound, .third = 0};
    register_calls::eax_of_recorded_call(game::address(*sound_play_rva), call);
}

std::vector<std::uint32_t> list_songs(std::uintptr_t list)
{
    const std::uintptr_t begin = music_list::entries_begin.get(list);
    const std::uintptr_t end = music_list::entries_end.get(list);
    std::vector<std::uint32_t> songs;
    for (std::uintptr_t entry = begin; entry < end; entry += music_list::entry_size) {
        songs.push_back(music_entry::music_id.get(entry));
    }
    return songs;
}

bool difficulty_playable(std::uintptr_t record, std::size_t difficulty)
{
    const std::uintptr_t function = game::address(*difficulty_playable_rva);
    if (running_edition() == Edition::heavenly_haven) {
        const int playable = register_calls::eax_of_recorded_call(function, {.ecx = difficulty, .edx = record});
        return static_cast<std::uint8_t>(playable) != 0;
    }
    return register_calls::al_of_eax_esi_call(function, record, difficulty) != 0;
}

std::optional<std::size_t> difficulty_in_list(std::uint32_t song, std::uint32_t wanted)
{
    const std::uintptr_t table = function_at<GameObjectFn>(game::address(*music_table_rva))();
    const std::uintptr_t record = register_calls::eax_of_eax_ecx_call(game::address(*music_record_rva), table, song);
    std::array<bool, most_difficulties> playable{};
    const std::span listed = std::span{playable}.first(*difficulties);
    for (std::size_t difficulty = 0; difficulty < listed.size(); ++difficulty) {
        listed[difficulty] = difficulty_playable(record, difficulty);
    }
    return listed_difficulty(wanted, listed);
}

std::vector<std::uint32_t> playable_lobby_songs(std::uint32_t wanted_difficulty)
{
    std::vector<std::uint32_t> songs;
    const std::uintptr_t targets = matching_target_list->get();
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

LobbyTarget next_lobby_target(std::uintptr_t scene)
{
    const std::uintptr_t list = layout::list_of(scene);
    const std::vector<std::uint32_t> lobbies = playable_lobby_songs(music_list::player_difficulty.get(list));
    if (!lobby_folders::lists_songs(scene)) {
        return next_lobby({}, std::nullopt, lobbies);
    }
    const std::vector<std::uint32_t> songs = list_songs(list);
    const std::int32_t cursor = music_list::cursor->get(list);
    const bool on_song = cursor >= 0 && std::cmp_less(cursor, songs.size());
    return next_lobby(songs, on_song ? std::optional{static_cast<std::size_t>(cursor)} : std::nullopt, lobbies);
}

void jump_in_list(safetyhook::Context& ctx, std::size_t position)
{
    const std::uintptr_t list = layout::list_of(ctx.ebp);
    if (music_list::cursor->get(list) == no_cursor && position != 0) {
        music_list::cursor->set(list, 0);
    }
    game_log::write(std::format("lobbies: jump to position {}", position));
    g_jump_target = position;
    ctx.eax = static_cast<std::uintptr_t>(static_cast<std::int32_t>(position) - music_list::cursor->get(list));
}

void leave_knobs_alone(safetyhook::Context& ctx)
{
    ctx.eax = 0;
    if (running_edition() == Edition::heavenly_haven) {
        ctx.esi = 0;
    } else {
        ctx.edi = 0;
    }
}

bool open_all_songs_folder(safetyhook::Context& ctx, std::uint32_t song)
{
    const std::uint32_t player_difficulty = music_list::player_difficulty.get(layout::list_of(ctx.ebp));
    const std::optional<std::size_t> difficulty = difficulty_in_list(song, player_difficulty);
    if (!difficulty
        || !lobby_folders::open_all_songs(
            ctx.ebp, {.song = song, .difficulty = static_cast<std::uint32_t>(*difficulty)})) {
        return false;
    }
    selecting_stack::fx_l_tapped.set(ctx.esp, 1);
    leave_knobs_alone(ctx);
    game_log::write(std::format("lobbies: open the ALL folder on song {}", song));
    return true;
}

void on_knob_ticks(safetyhook::Context& ctx)
{
    g_jump_target.reset();
    lobby_folders::forget();
    if (ctx.eax != 0 || !lobby_button_pressed()) {
        return;
    }
    const LobbyTarget target = next_lobby_target(ctx.ebp);
    if (const auto* in_list = std::get_if<LobbyInList>(&target)) {
        jump_in_list(ctx, in_list->position);
        return;
    }
    const auto* elsewhere = std::get_if<LobbyElsewhere>(&target);
    if (elsewhere == nullptr || !open_all_songs_folder(ctx, elsewhere->song)) {
        game_log::write("lobbies: no song has a lobby");
        play_error_sound();
    }
}

void on_cursor_step(safetyhook::Context& ctx)
{
    if (g_jump_target) {
        selecting_stack::fx_held.set(ctx.esp, 0);
    }
}

void on_cursor_stepped(safetyhook::Context& ctx)
{
    if (!g_jump_target) {
        return;
    }
    g_jump_target.reset();
    const std::uintptr_t list = layout::list_of(ctx.ebp);
    if (static_cast<std::uint8_t>(ctx.eax) == 0 || list_songs(list).size() < music_list::grid_minimum) {
        return;
    }
    const auto row = static_cast<std::size_t>(music_list::cursor->get(list)) / music_list::grid_columns;
    const auto view = static_cast<std::size_t>(music_list::view_row.get(list));
    const auto rows = static_cast<std::size_t>(music_list::rows.get(list));
    music_list::view_row.set(list, static_cast<std::int32_t>(view_showing(row, view, rows, music_list::shown_rows)));
}

void on_cursor_step_with_view(safetyhook::Context& ctx)
{
    if (!g_jump_target) {
        return;
    }
    g_jump_target.reset();
    cursor_step_arguments::fx_held.set(ctx.esp, 0);
    cursor_step_arguments::view_follows.set(ctx.esp, 1);
}

bool follow_jumps()
{
    if (running_edition() == Edition::heavenly_haven) {
        g_cursor_step_hook = game::mid_hook_at(cursor_step_in_heavenly_haven, on_cursor_step_with_view);
        return static_cast<bool>(g_cursor_step_hook);
    }
    g_cursor_step_hook = game::mid_hook_at(cursor_step_in_gravity_wars, on_cursor_step);
    g_cursor_stepped_hook = game::mid_hook_at(cursor_stepped_in_gravity_wars, on_cursor_stepped);
    return g_cursor_step_hook && g_cursor_stepped_hook;
}

}

bool install()
{
    g_knob_ticks_hook = game::mid_hook_at(*selecting_knob_ticks, on_knob_ticks);
    return g_knob_ticks_hook && follow_jumps() && lobby_folders::install();
}

}
