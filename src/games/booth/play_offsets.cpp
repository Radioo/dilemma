#include "games/booth/play_offsets.h"
#include "core/units.h"

#include "core/afp_math.h"
#include "core/memory.h"
#include "features/afp_clips.h"
#include "features/offset_rows.h"
#include "features/play_offsets.h"
#include "features/profile_offsets.h"
#include "games/booth/afp_layout.h"
#include "games/booth/afp_objects.h"
#include "games/booth/audio.h"
#include "games/booth/game_layout.h"
#include "games/booth/song_ticks.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <optional>

namespace dilemma::booth::play_offsets {

namespace {

namespace offsets = dilemma::play_offsets;

constexpr CodeSite note_field_scroll_call{0x52878, {0xE8, 0xF3, 0x0B, 0x00, 0x00}};
constexpr CodeSite laser_scroll_call{0x50FD6, {0xE8, 0x75, 0x10, 0x00, 0x00}};
constexpr std::uintptr_t note_field_scroll_position = 0x53470;
constexpr std::uintptr_t laser_scroll_position = 0x52050;

constexpr std::int32_t first_song_phase = 2;
constexpr std::int32_t first_track = 1;

namespace matching {
constexpr const char* anchor_clip = "hispeed_0_usr";
constexpr const char* green_digit = "bpm_num0";
constexpr float first_row_gap = 34.0F;
constexpr int depth = 2;
constexpr offset_rows::Layout row_layout{.cell_pitch = 14.0F, .row_pitch = 16.0F, .text_scale = 0.65F};
}

struct Display {
    std::uintptr_t layer = 0;
    int anchor = 0;
    int container = 0;
    offset_rows::Rows rows;
};

bool g_in_matching = false;
Display g_display;

int applied_audio_ms()
{
    return audio::song_locked() ? offsets::value(offsets::audio) : 0;
}

double video_delay_ticks()
{
    return static_cast<double>(applied_audio_ms() + offsets::value(offsets::video)) * song_ticks::ticks_per_second()
        / units::milliseconds_per_second;
}

double call_scroll(std::uintptr_t function, int tick, int* cursor, std::uintptr_t field)
{
    return register_calls::st0_of_edx_esi_call(function, static_cast<std::uint32_t>(tick), address_of(cursor), field);
}

double delayed_scroll(std::uintptr_t rva, int tick, int* cursor, std::uintptr_t field)
{
    const std::uintptr_t function = game::address(rva);
    const double delay = video_delay_ticks();
    if (delay == 0.0) {
        return call_scroll(function, tick, cursor, field);
    }
    const double exact = static_cast<double>(tick) - delay;
    const double whole = std::floor(exact);
    const int first = static_cast<int>(whole);
    const double from = call_scroll(function, first, cursor, field);
    const double to = call_scroll(function, first + 1, cursor, field);
    return from + (exact - whole) * (to - from);
}

double __cdecl note_field_scroll(int tick, int* cursor, std::uintptr_t field)
{
    return delayed_scroll(note_field_scroll_position, tick, cursor, field);
}

double __cdecl laser_scroll(int tick, int* cursor, std::uintptr_t field)
{
    return delayed_scroll(laser_scroll_position, tick, cursor, field);
}

__declspec(naked) void note_field_scroll_thunk()
{
    __asm {
        push dword ptr [esp + 4]
        push esi
        push edx
        call note_field_scroll
        add esp, 12
        ret 4
    }
}

__declspec(naked) void laser_scroll_thunk()
{
    __asm {
        push dword ptr [esp + 4]
        push esi
        push edx
        call laser_scroll
        add esp, 12
        ret 4
    }
}

std::optional<float> bitmap_width(const char* name)
{
    std::uint32_t id = 0;
    int texture_width = 0;
    int texture_height = 0;
    float u0 = 0.0F;
    float u1 = 0.0F;
    float v0 = 0.0F;
    float v1 = 0.0F;
    if (!layout::functions::bitmap_info.get()(&id, &texture_width, &texture_height, &u0, &u1, &v0, &v1, name)) {
        return std::nullopt;
    }
    return (u1 - u0) * static_cast<float>(texture_width);
}

bool build_display(std::uintptr_t layer)
{
    const int anchor = afp_clips::find(layout::BM2DLayer::afp_layer.get(layer), matching::anchor_clip);
    const std::optional<float> green_width = bitmap_width(matching::green_digit);
    if (!afp_clips::valid(anchor) || !green_width) {
        return false;
    }
    const std::uintptr_t parent = afp_layout::object::parent.get(afp_objects::object_of(anchor));
    const int container = afp_clips::create(afp_objects::clip_of(parent), "dilemma_offsets", matching::depth);
    if (!afp_clips::valid(container)) {
        return false;
    }
    offset_rows::build(g_display.rows, matching::row_layout,
        {container, *green_width - offset_rows::width(matching::row_layout, audio::song_locked()),
            audio::song_locked()});
    afp_clips::set_visible(container, false);
    g_display.layer = layer;
    g_display.anchor = anchor;
    g_display.container = container;
    return true;
}

void update_display(std::uintptr_t hud)
{
    const std::uintptr_t layer = layout::game_hud::matching_panel.get(hud);
    if (layer == 0) {
        return;
    }
    const bool current
        = g_display.layer == layer && afp_clips::valid(g_display.container) && afp_clips::valid(g_display.anchor);
    if (!current && !build_display(layer)) {
        return;
    }
    const std::uintptr_t anchor = afp_objects::object_of(g_display.anchor);
    afp_clips::set_matrix(g_display.container,
        afp_math::multiply(afp_math::translation(0.0F, matching::first_row_gap), afp_objects::local_matrix(anchor)));
    afp_clips::set_color(g_display.container, afp_objects::color_of(anchor));
    afp_clips::set_visible(g_display.container, offsets::any_set() && afp_objects::is_shown(anchor));
    offset_rows::show(g_display.rows, matching::row_layout);
}

}

bool install()
{
    if (!game::matches(note_field_scroll_call) || !game::matches(laser_scroll_call)) {
        return false;
    }
    game::redirect_call(note_field_scroll_call, &note_field_scroll_thunk);
    game::redirect_call(laser_scroll_call, &laser_scroll_thunk);
    return true;
}

void update(std::uintptr_t hud)
{
    const bool matching = layout::game_hud::phase.get(hud) < first_song_phase;
    if (matching && !g_in_matching && layout::game_hud::track.get(hud) == first_track) {
        offsets::set(profile_offsets::take_loaded().value_or(offsets::Values{}));
    }
    g_in_matching = matching;
    profile_offsets::remember({offsets::value(offsets::audio), offsets::value(offsets::video)});
    const std::uintptr_t device = layout::globals::card_unit_device.get();
    if (device != 0) {
        offsets::read_keypad(layout::CCardUnitDevice::keys_held.get(device), matching, audio::song_locked());
    }
    update_display(hud);
}

int audio_ms()
{
    return offsets::value(offsets::audio);
}

}
