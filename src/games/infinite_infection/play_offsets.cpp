#include "games/infinite_infection/play_offsets.h"
#include "core/units.h"

#include "features/afp_clips.h"
#include "features/offset_rows.h"
#include "features/play_offsets.h"
#include "features/profile_offsets.h"
#include "features/tick_units.h"
#include "games/infinite_infection/audio.h"
#include "games/infinite_infection/game_layout.h"
#include "games/infinite_infection/song_ticks.h"
#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>

namespace dilemma::infinite_infection::play_offsets {

namespace {

namespace offsets = dilemma::play_offsets;

constexpr CodeSite draw_adjust_set{0x89CA0, {0xDD, 0x44, 0x24, 0x04, 0xDD}};
constexpr CodeSite song_position_read{0x945B0, {0xB8, 0x01, 0x00, 0x00, 0x00}};
constexpr std::int32_t first_song_phase = 2;

namespace matching {
constexpr std::array<const char*, 4> green_digits{"his_6_usr", "his_7_usr", "his_8_usr", "his_9_usr"};
constexpr const char* name = "dilemma_offsets";
constexpr int depth = 2;
constexpr float gap = 4.0F;
constexpr offset_rows::Layout row_layout{.cell_pitch = 12.0F,
    .row_pitch = 12.0F,
    .text_scale = 0.6F,
    .arrangement = offset_rows::Arrangement::side_by_side,
    .column_gap = 8.0F};
}

struct Display {
    int layer = 0;
    std::array<int, matching::green_digits.size()> digits{};
    int container = 0;
    offset_rows::Rows rows;
};

safetyhook::InlineHook g_draw_adjust_hook;
safetyhook::InlineHook g_song_position_hook;
std::optional<double> g_game_draw_adjust;
double g_applied_delay = 0.0;
bool g_in_matching = false;
Display g_display;

double video_delay_ticks()
{
    return static_cast<double>(offsets::value(offsets::audio) + offsets::value(offsets::video))
        * song_ticks::ticks_per_second() / units::milliseconds_per_second;
}

std::int32_t __cdecl hooked_song_position_read()
{
    const auto played = g_song_position_hook.ccall<std::int32_t>();
    if (played <= 0) {
        return played;
    }
    const std::int32_t heard = std::max(0, played + offsets::value(offsets::audio) + audio::device_offset_ms());
    layout::globals::song_position_ms.set(heard);
    return heard;
}

void __cdecl hooked_draw_adjust_set(double ticks)
{
    g_game_draw_adjust = ticks * song_ticks::ticks_per_second() / tick_units::stock_ticks_per_second;
    g_applied_delay = video_delay_ticks();
    g_draw_adjust_hook.ccall<void>(*g_game_draw_adjust - g_applied_delay);
}

void apply_video_delay()
{
    const double delay = video_delay_ticks();
    if (!g_game_draw_adjust || delay == g_applied_delay) {
        return;
    }
    g_applied_delay = delay;
    g_draw_adjust_hook.ccall<void>(*g_game_draw_adjust - delay);
}

bool build_display(int layer)
{
    for (std::size_t i = 0; i < matching::green_digits.size(); ++i) {
        g_display.digits[i] = afp_clips::find(layer, matching::green_digits[i]);
        if (!afp_clips::valid(g_display.digits[i])) {
            return false;
        }
    }
    const std::optional<int> parent = afp_clips::parent(g_display.digits[0]);
    if (!parent) {
        return false;
    }
    const int container = afp_clips::create(*parent, matching::name, matching::depth);
    if (!afp_clips::valid(container)) {
        return false;
    }
    offset_rows::build(
        g_display.rows, matching::row_layout, {container, -offset_rows::width(matching::row_layout, true), true});
    afp_clips::set_visible(container, false);
    g_display.layer = layer;
    g_display.container = container;
    return true;
}

std::uintptr_t hi_speed_panel(std::uintptr_t hud)
{
    const std::uintptr_t box = layout::game_hud::hi_speed_box.get(hud);
    return box != 0 ? layout::cLcHiSpeed::panel.get(box) : 0;
}

void update_display(std::uintptr_t hud)
{
    const std::uintptr_t panel = hi_speed_panel(hud);
    if (panel == 0) {
        return;
    }
    const int layer = layout::BM2DLayer::afp_layer.get(panel);
    const bool current = g_display.layer == layer && afp_clips::valid(g_display.container)
        && std::ranges::all_of(g_display.digits, [](int clip) { return afp_clips::valid(clip); });
    if (!current && !build_display(layer)) {
        return;
    }
    float right = 0.0F;
    float bottom = 0.0F;
    for (const int digit : g_display.digits) {
        const afp_math::Matrix matrix = afp_clips::matrix_of(digit);
        const std::array<float, 2> anchor = afp_clips::anchor_of(digit);
        using namespace afp_math::matrix_index;
        right = std::max(right, matrix[tx] + anchor[0] * matrix[a]);
        bottom = std::max(bottom, matrix[ty] + anchor[1] * matrix[d]);
    }
    afp_clips::set_position(g_display.container, right, bottom + matching::gap);
    afp_clips::set_color(g_display.container, afp_clips::color_of(g_display.digits[0]));
    afp_clips::set_visible(g_display.container, offsets::any_set() && afp_clips::is_shown(g_display.digits[0]));
    offset_rows::show(g_display.rows, matching::row_layout);
}

bool first_track()
{
    const std::uintptr_t results = layout::globals::credit_results.get();
    return results != 0 && layout::credit_results::tracks.get(results) == 0;
}

}

bool install()
{
    if (!game::matches(draw_adjust_set) || !game::matches(song_position_read)) {
        return false;
    }
    g_draw_adjust_hook = game::inline_hook_at(draw_adjust_set, &hooked_draw_adjust_set);
    g_song_position_hook = game::inline_hook_at(song_position_read, &hooked_song_position_read);
    return true;
}

void update(std::uintptr_t hud)
{
    const bool matching = layout::game_hud::phase.get(hud) < first_song_phase;
    if (matching && !g_in_matching && first_track()) {
        offsets::set(profile_offsets::take_loaded().value_or(offsets::Values{}));
    }
    g_in_matching = matching;
    profile_offsets::remember({offsets::value(offsets::audio), offsets::value(offsets::video)});
    const std::uintptr_t device = layout::globals::card_unit_device.get();
    if (device != 0) {
        offsets::read_keypad(layout::CCardUnitDevice::keys_held.get(device), matching, true);
    }
    apply_video_delay();
    update_display(hud);
}

}
