#include "games/gravity_wars/lane_halfway.h"

#include "core/saved_bytes.h"
#include "core/song_halves.h"
#include "core/units.h"
#include "games/gravity_wars/song_layout.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <numeric>

namespace dilemma::gravity_wars::lane_halfway {

namespace {

constexpr CodeSite cursor_filter{0x11BA27, {0x8A, 0xD8, 0x83, 0xCF, 0xFF}};
constexpr std::uintptr_t hold_glow = 0x11BC1A;
constexpr CodeSite hit_effect_countdown{0x11BEBC, {0x8D, 0xB5, 0xB0, 0x00, 0x00}};
constexpr std::uintptr_t after_hit_effect_countdown = 0x11BF12;
constexpr CodeSite spin_step{0x11CDC0, {0x83, 0xEC, 0x20, 0x53, 0x56}};
constexpr CodeSite spin_step_done{0x11D12D, {0x0F, 0xB7, 0x86, 0x7A, 0x01}};
constexpr CodeSite ring_turns{0x11D16A, {0x0F, 0xBF, 0x96, 0x68, 0x01}};
constexpr CodeSite ring_rests{0x11D217, {0x8B, 0x56, 0x24, 0xDB, 0x82}};
constexpr CodeSite wobble_added{0x11A58E, {0xDD, 0x85, 0x70, 0x01, 0x00}};
constexpr CodeSite tilt_target{0x10C609, {0x33, 0xC0, 0x38, 0x47, 0x2C}};
constexpr CodeSite lasers_updated{0x11A162, {0x8B, 0x4D, 0x30, 0x8B, 0x55}};
constexpr CodeSite laser_shapes_built{0x10C45A, {0x33, 0xF6, 0x8D, 0x5C, 0x24}};

constexpr std::uintptr_t held_lasers_on_stack = 0x60;
constexpr std::uintptr_t knob_snaps_on_stack = 0x78;
constexpr std::uintptr_t knob_snap_stride = 0xC;
constexpr std::int32_t no_knob_snap = 0x7FFFFFFF;

constexpr std::uintptr_t lane_motion = 0x118;
constexpr std::size_t lane_motion_size = 0x70;
constexpr std::array turns{
    Field<std::int16_t>{0x120}, Field<std::int16_t>{0x158}, Field<std::int16_t>{0x168}, Field<std::int16_t>{0x178}};
constexpr Field<std::int32_t> slide{0x124};
constexpr std::array scales{Field<double>{0x118}, Field<double>{0x160}, Field<double>{0x170}};
constexpr std::size_t lanes_size = 2 * song_layout::lasers::lane_stride;
constexpr std::size_t scroll_state_size = 0x44;
constexpr std::size_t tilt_size = 0x34;
constexpr Field<float> wobble_angle{0x18};
constexpr Field<float> wobbled_angle{0x24};
constexpr game::Global<std::int32_t> laser_offset{0x8143CF0};
constexpr std::array lane_pads{song_layout::play::left_pad, song_layout::play::right_pad};
constexpr int plain_line = 0;
constexpr int line_tail = 2;

struct Ring {
    std::uintptr_t tail = 0;
    std::uintptr_t display = 0;
};

using LaneMotion = std::array<std::uint8_t, lane_motion_size>;
using HeldLasers = std::array<std::uintptr_t, 2>;

bool g_second = false;
Ring g_ring;
float g_wobble = 0.0F;
LaneMotion g_motion_now{};
std::int32_t g_tilt_now = 0;
std::array<std::uint8_t, 2> g_lines_active{};
HeldLasers g_held_lasers{};
SavedBytes<lane_motion_size> g_motion;
SavedBytes<lanes_size> g_lanes;
SavedBytes<scroll_state_size> g_scroll_state;
SavedBytes<tilt_size> g_tilt;

std::uintptr_t lasers_of(std::uintptr_t play)
{
    return song_layout::play::lasers.get(play);
}

void on_cursor_filter(safetyhook::Context& ctx)
{
    if (g_second) {
        ctx.eip = game::address(hold_glow);
    }
}

void on_hit_effect_countdown(safetyhook::Context& ctx)
{
    if (g_second) {
        ctx.edi = 1;
        ctx.eip = game::address(after_hit_effect_countdown);
    }
}

void move_tick(std::uintptr_t play, std::int32_t by)
{
    const std::uintptr_t work = song_layout::play::work.get(play);
    song_layout::work::tick.set(work, song_layout::work::tick.get(work) + by);
}

void on_spin_step(safetyhook::Context& ctx)
{
    if (g_second) {
        move_tick(ctx.eax, 1);
    }
}

template <typename T> T motion_now(const Field<T>& field)
{
    return read<T>(address_of(g_motion_now.data()) + field.offset - lane_motion);
}

void settle_halfway(std::uintptr_t play)
{
    for (const Field<std::int16_t>& turn : turns) {
        turn.set(play, song_halves::halfway_turn(motion_now(turn), turn.get(play)));
    }
    for (const Field<double>& scale : scales) {
        scale.set(play, std::midpoint(motion_now(scale), scale.get(play)));
    }
    slide.set(play, std::midpoint(motion_now(slide), slide.get(play)));
    const std::uintptr_t lasers = lasers_of(play);
    song_layout::lasers::tilt.set(lasers, std::midpoint(g_tilt_now, song_layout::lasers::tilt.get(lasers)));
}

void on_spin_step_done(safetyhook::Context& ctx)
{
    if (!g_second) {
        return;
    }
    move_tick(ctx.esi, -1);
    settle_halfway(ctx.esi);
    ctx.ebx = g_ring.display;
    ctx.eip = g_ring.tail;
}

void on_ring_turns(safetyhook::Context& ctx)
{
    if (!g_second) {
        g_ring = {.tail = game::address(ring_turns.rva), .display = ctx.ebx};
    }
}

void on_ring_rests(safetyhook::Context& ctx)
{
    if (!g_second) {
        g_ring = {.tail = game::address(ring_rests.rva), .display = ctx.ebx};
    }
}

void on_wobble_added(safetyhook::Context& ctx)
{
    const std::uintptr_t tilt = song_layout::play::work.get(ctx.ebp) + song_layout::work::tilt;
    const float angle = wobble_angle.get(tilt);
    const float wobble = wobbled_angle.get(ctx.esp) - angle;
    if (g_second) {
        wobbled_angle.set(ctx.esp, angle + std::midpoint(g_wobble, wobble));
    } else {
        g_wobble = wobble;
    }
}

void on_tilt_target(safetyhook::Context& ctx)
{
    if (g_second) {
        song_layout::lasers::left_line_active.set(ctx.edi, g_lines_active[0]);
        song_layout::lasers::right_line_active.set(ctx.edi, g_lines_active[1]);
    }
}

bool line_drawn_straight_on(std::uintptr_t section)
{
    const int kind = song_layout::section::kind.get(section);
    return kind == plain_line || kind == line_tail;
}

void follow_line(std::uintptr_t play, std::uintptr_t section, std::int32_t tick)
{
    const auto lane = static_cast<std::size_t>(song_layout::section::lane.get(section));
    if (lane >= lane_pads.size() || !line_drawn_straight_on(section)
        || song_layout::lasers::follow_grace.get(lasers_of(play) + lane * song_layout::lasers::lane_stride) <= 0) {
        return;
    }
    const auto position = song_halves::laser_position_half_tick_after(
        {.start_tick = song_layout::section::start_tick.get(section),
            .length = song_layout::section::length.get(section),
            .start_position = song_layout::section::start_position.get(section),
            .end_position = song_layout::section::end_position.get(section)},
        tick);
    if (position) {
        song_layout::knob::position.set(lane_pads[lane].get(play), *position);
    }
}

void on_lasers_updated(safetyhook::Context& ctx)
{
    if (!g_second) {
        return;
    }
    g_lanes.restore();
    const std::uintptr_t sections = lasers_of(ctx.ebp) + song_layout::lasers::sections;
    const std::int32_t tick = song_layout::work::tick.get(song_layout::play::work.get(ctx.ebp)) - laser_offset.get();
    for (std::uintptr_t i = 0; i < song_layout::lasers::section_count; ++i) {
        follow_line(ctx.ebp, sections + i * song_layout::lasers::section_stride, tick);
    }
}

void on_laser_shapes_built(safetyhook::Context& ctx)
{
    if (!g_second) {
        g_held_lasers = read<HeldLasers>(ctx.esp + held_lasers_on_stack);
        return;
    }
    write(ctx.esp + held_lasers_on_stack, g_held_lasers);
    for (std::size_t lane = 0; lane < g_held_lasers.size(); ++lane) {
        if (g_held_lasers[lane] != 0) {
            write(ctx.esp + knob_snaps_on_stack + lane * knob_snap_stride, no_knob_snap);
        }
    }
}

struct Hook {
    CodeSite site;
    safetyhook::MidHookFn callback;
};

constexpr std::array hooks{
    Hook{cursor_filter, on_cursor_filter},
    Hook{hit_effect_countdown, on_hit_effect_countdown},
    Hook{spin_step, on_spin_step},
    Hook{spin_step_done, on_spin_step_done},
    Hook{ring_turns, on_ring_turns},
    Hook{ring_rests, on_ring_rests},
    Hook{wobble_added, on_wobble_added},
    Hook{tilt_target, on_tilt_target},
    Hook{lasers_updated, on_lasers_updated},
    Hook{laser_shapes_built, on_laser_shapes_built},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    if (!std::ranges::all_of(hooks, [](const Hook& hook) { return game::matches(hook.site); })) {
        return false;
    }
    std::ranges::transform(
        hooks, g_hooks.begin(), [](const Hook& hook) { return game::mid_hook_at(hook.site, hook.callback); });
    return std::ranges::all_of(g_hooks, [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); });
}

void begin(std::uintptr_t play)
{
    const std::uintptr_t lasers = lasers_of(play);
    g_motion_now = read<LaneMotion>(play + lane_motion);
    g_tilt_now = song_layout::lasers::tilt.get(lasers);
    g_lines_active
        = {song_layout::lasers::left_line_active.get(lasers), song_layout::lasers::right_line_active.get(lasers)};
    g_motion.save(play + lane_motion);
    g_lanes.save(lasers + song_layout::lasers::lanes);
    g_scroll_state.save(lasers + song_layout::lasers::scroll_state);
    g_tilt.save(song_layout::play::work.get(play) + song_layout::work::tilt);
    g_second = true;
}

void end()
{
    g_second = false;
}

void undo_before_next_frame()
{
    g_motion.restore();
    g_scroll_state.restore();
    g_tilt.restore();
}

}
