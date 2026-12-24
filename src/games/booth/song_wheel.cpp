#include "games/booth/song_wheel.h"

#include "games/booth/music_select.h"
#include "games/booth/song_catalog.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <utility>

namespace dilemma::booth::song_wheel {

namespace {

constexpr CodeSite selecting_sort_arc_result{0x46477, {0x8B, 0x44, 0x24, 0x18, 0x85}};
constexpr CodeSite apply_jump_cursor_store{0x48681, {0x8B, 0xF3, 0x89, 0x43, 0x14}};
constexpr std::uintptr_t sort_by_release_rva = 0x447B0;
constexpr std::uintptr_t song_table_rva = 0x5128B98;
constexpr std::uintptr_t song_record_size = 0x1840;
constexpr Field<std::uint32_t> song_id{0x0};
constexpr Field<std::array<std::uint32_t, song_catalog::chart_count>> open_levels{0x514};

constexpr Field<std::int32_t> sort_arc_result{0x18};
constexpr std::int32_t sort_arc_ready = 2;
constexpr std::int32_t sort_arc_jump_cursor = 3;

safetyhook::MidHook g_sort_arc_result_hook;
safetyhook::MidHook g_jump_cursor_hook;
Chooser g_chooser = nullptr;
std::optional<std::size_t> g_song_asked;
std::optional<std::int32_t> g_jump_target;
dilemma::sub_screen::SongChoice g_choice;

std::uintptr_t song_record(std::uint32_t row)
{
    return game::address(song_table_rva) + row * song_record_size;
}

std::size_t song_in_row(std::uint32_t row)
{
    return song_id.get(song_record(row));
}

void note_open_charts(std::uint32_t row)
{
    const std::size_t song = song_in_row(row);
    if (song >= dilemma::sub_screen::song_id_limit) {
        return;
    }
    const auto levels = open_levels.get(song_record(row));
    for (std::size_t chart = 0; chart < levels.size(); ++chart) {
        g_choice.playable.at(chart).set(song, levels.at(chart) != 0);
    }
}

std::optional<std::int32_t> position_of(std::uintptr_t music_select, std::size_t song)
{
    const auto rows = music_select::song_rows.get(music_select);
    const auto shown = std::clamp<std::ptrdiff_t>(
        music_select::shown_count.get(music_select), 0, static_cast<std::ptrdiff_t>(rows.size()));
    const auto end = std::next(rows.begin(), shown);
    const auto found = std::ranges::find(rows.begin(), end, song, song_in_row);
    return found == end ? std::nullopt : std::optional(static_cast<std::int32_t>(found - rows.begin()));
}

void show_every_song(std::uintptr_t music_select)
{
    const int shown = register_calls::eax_of_recorded_call(game::address(sort_by_release_rva),
        {.esi = music_select::sort_arc.at(music_select),
            .first = music_select::song_rows.at(music_select),
            .second = static_cast<std::uintptr_t>(music_select::song_count.get(music_select))});
    music_select::shown_count.set(music_select, shown);
}

std::optional<std::int32_t> asked_position(std::uintptr_t music_select)
{
    const std::optional<std::size_t> song = std::exchange(g_song_asked, std::nullopt);
    if (!song) {
        return std::nullopt;
    }
    const std::optional<std::int32_t> position = position_of(music_select, *song);
    if (position) {
        return position;
    }
    show_every_song(music_select);
    return position_of(music_select, *song);
}

void remember_choice(std::uintptr_t music_select)
{
    const auto rows = music_select::song_rows.get(music_select);
    const std::int32_t count = music_select::song_count.get(music_select);
    g_choice = {.difficulty = static_cast<std::size_t>(std::max(music_select::difficulty.get(music_select), 0))};
    for (std::size_t index = 0; index < rows.size() && std::cmp_less(index, count); ++index) {
        note_open_charts(rows.at(index));
    }
}

void on_sort_arc_result(safetyhook::Context& ctx)
{
    const std::uintptr_t music_select = ctx.ebp;
    remember_choice(music_select);
    if (sort_arc_result.get(ctx.esp) != 0 || music_select::sort_arc_state.get(music_select) != sort_arc_ready) {
        return;
    }
    std::optional<std::int32_t> target = asked_position(music_select);
    if (!target && g_chooser != nullptr) {
        target = g_chooser(music_select);
    }
    if (target) {
        g_jump_target = target;
        sort_arc_result.set(ctx.esp, sort_arc_jump_cursor);
    }
}

void on_jump_cursor_store(safetyhook::Context& ctx)
{
    if (g_jump_target) {
        ctx.eax = static_cast<std::uintptr_t>(*g_jump_target);
        g_jump_target.reset();
    }
}

}

bool install()
{
    if (!g_sort_arc_result_hook) {
        g_sort_arc_result_hook = game::mid_hook_at(selecting_sort_arc_result, on_sort_arc_result);
    }
    if (!g_jump_cursor_hook) {
        g_jump_cursor_hook = game::mid_hook_at(apply_jump_cursor_store, on_jump_cursor_store);
    }
    return g_sort_arc_result_hook && g_jump_cursor_hook;
}

void jump_when_asked_by(Chooser chooser)
{
    g_chooser = chooser;
}

void jump_to_song(std::size_t song)
{
    g_song_asked = song;
}

const dilemma::sub_screen::SongChoice& song_choice()
{
    return g_choice;
}

}
