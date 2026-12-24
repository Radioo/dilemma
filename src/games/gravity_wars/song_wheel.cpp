#include "games/gravity_wars/song_wheel.h"

#include "core/lobby_songs.h"
#include "core/ring_view.h"
#include "features/system_sound.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/lobby_folders.h"
#include "games/gravity_wars/music_select_layout.h"
#include "games/gravity_wars/scene_ids.h"
#include "games/gravity_wars/system_sounds.h"
#include "hook/game_log.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <format>
#include <span>
#include <utility>

namespace dilemma::gravity_wars::song_wheel {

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
constexpr PerEdition<std::uintptr_t> music_table_rva{.gravity_wars = 0x17E710, .heavenly_haven = 0x1B2360};
constexpr PerEdition<std::uintptr_t> music_record_rva{.gravity_wars = 0x1893F0, .heavenly_haven = 0x1C1000};
constexpr PerEdition<std::uintptr_t> difficulty_playable_rva{.gravity_wars = 0x158AA0, .heavenly_haven = 0x17DDC0};

namespace music_entry {
constexpr Field<std::uint32_t> music_id{0x00};
}

namespace cursor_step_arguments {
constexpr Field<std::uint32_t> fx_held{0x8};
constexpr Field<std::uint32_t> view_follows{0xC};
}

constexpr std::int32_t no_cursor = -1;
constexpr std::size_t most_difficulties = dilemma::sub_screen::most_charts;
constexpr PerEdition<std::size_t> difficulties{.gravity_wars = 4, .heavenly_haven = most_difficulties};
constexpr PerEdition<std::uint32_t> song_limit{.gravity_wars = 1024, .heavenly_haven = 1536};

using GameObjectFn = std::uintptr_t(__cdecl*)();
using OpenCharts = std::array<bool, most_difficulties>;

safetyhook::MidHook g_knob_ticks_hook;
safetyhook::MidHook g_cursor_step_hook;
safetyhook::MidHook g_cursor_stepped_hook;
Chooser g_chooser = nullptr;
std::optional<std::uint32_t> g_song_asked;
std::optional<std::size_t> g_jump_target;
dilemma::sub_screen::SongChoice g_choice;
bool g_charts_wanted = false;

bool difficulty_playable(std::uintptr_t record, std::size_t difficulty)
{
    const std::uintptr_t function = game::address(*difficulty_playable_rva);
    if (running_edition() == Edition::heavenly_haven) {
        const int playable = register_calls::eax_of_recorded_call(function, {.ecx = difficulty, .edx = record});
        return static_cast<std::uint8_t>(playable) != 0;
    }
    return register_calls::al_of_eax_esi_call(function, record, difficulty) != 0;
}

OpenCharts open_charts(std::uint32_t song)
{
    const std::uintptr_t table = function_at<GameObjectFn>(game::address(*music_table_rva))();
    const std::uintptr_t record = register_calls::eax_of_eax_ecx_call(game::address(*music_record_rva), table, song);
    OpenCharts playable{};
    for (std::size_t difficulty = 0; difficulty < *difficulties; ++difficulty) {
        playable.at(difficulty) = difficulty_playable(record, difficulty);
    }
    return playable;
}

void note_playable_charts()
{
    for (std::uint32_t song = 1; song < *song_limit; ++song) {
        const OpenCharts playable = open_charts(song);
        for (std::size_t chart = 0; chart < playable.size(); ++chart) {
            g_choice.playable.at(chart).set(song, playable.at(chart));
        }
    }
}

void remember_choice(std::uintptr_t scene)
{
    if (std::exchange(g_charts_wanted, false)) {
        note_playable_charts();
    }
    g_choice.difficulty = music_list::player_difficulty.get(layout::list_of(scene));
}

void jump_in_list(safetyhook::Context& ctx, std::size_t position)
{
    const std::uintptr_t list = layout::list_of(ctx.ebp);
    if (music_list::cursor->get(list) == no_cursor && position != 0) {
        music_list::cursor->set(list, 0);
    }
    game_log::write(std::format("songs: jump to position {}", position));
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
    game_log::write(std::format("songs: open the ALL folder on song {}", song));
    return true;
}

void go_to_song(safetyhook::Context& ctx, std::uint32_t song)
{
    const std::vector<std::uint32_t> songs = shown_songs(ctx.ebp);
    const auto found = std::ranges::find(songs, song);
    if (found != songs.end()) {
        jump_in_list(ctx, static_cast<std::size_t>(found - songs.begin()));
        return;
    }
    if (!open_all_songs_folder(ctx, song)) {
        game_log::write(std::format("songs: song {} is not on the music select", song));
        system_sound::play(*system_sounds, &system_sound::Layout::refused);
    }
}

void on_knob_ticks(safetyhook::Context& ctx)
{
    g_jump_target.reset();
    lobby_folders::forget();
    remember_choice(ctx.ebp);
    if (ctx.eax != 0) {
        return;
    }
    std::optional<std::uint32_t> song = std::exchange(g_song_asked, std::nullopt);
    if (!song && g_chooser != nullptr) {
        song = g_chooser(ctx.ebp);
    }
    if (song) {
        go_to_song(ctx, *song);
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
    if (static_cast<std::uint8_t>(ctx.eax) == 0 || shown_songs(ctx.ebp).size() < music_list::grid_minimum) {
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
    if (g_knob_ticks_hook) {
        return true;
    }
    g_knob_ticks_hook = game::mid_hook_at(*selecting_knob_ticks, on_knob_ticks);
    return g_knob_ticks_hook && follow_jumps() && lobby_folders::install();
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
    if (scene_id::current->get() != scene_id::scenes->music_select) {
        g_charts_wanted = true;
        g_song_asked.reset();
    }
    return g_choice;
}

std::optional<std::size_t> difficulty_in_list(std::uint32_t song, std::uint32_t wanted)
{
    const OpenCharts playable = open_charts(song);
    return listed_difficulty(wanted, std::span{playable}.first(*difficulties));
}

std::vector<std::uint32_t> shown_songs(std::uintptr_t scene)
{
    if (!lobby_folders::lists_songs(scene)) {
        return {};
    }
    const std::uintptr_t list = layout::list_of(scene);
    const std::uintptr_t end = music_list::entries_end.get(list);
    std::vector<std::uint32_t> songs;
    for (std::uintptr_t entry = music_list::entries_begin.get(list); entry < end; entry += music_list::entry_size) {
        songs.push_back(music_entry::music_id.get(entry));
    }
    return songs;
}

}
