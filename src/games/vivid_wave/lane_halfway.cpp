#include "games/vivid_wave/lane_halfway.h"

#include "core/saved_bytes.h"
#include "core/song_halves.h"
#include "core/units.h"
#include "games/vivid_wave/code_hooks.h"
#include "games/vivid_wave/song_layout.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <optional>

namespace dilemma::vivid_wave::lane_halfway {

namespace {

constexpr CodeSite cursor_filter{0x531A05, {0x44, 0x38, 0xB6, 0xF1, 0x01}};
constexpr std::uintptr_t hold_glow = 0x531B66;
constexpr CodeSite hit_effect_countdown{0x532290, {0x8B, 0x03, 0x85, 0xC0, 0x78}};
constexpr std::uintptr_t after_hit_effect_countdown = 0x5322D6;
constexpr CodeSite spin_step{0x534360, {0x48, 0x8B, 0xC4, 0x55, 0x41}};
constexpr CodeSite spin_step_done{0x5348DC, {0x0F, 0xB7, 0x8F, 0x22, 0x02}};
constexpr CodeSite ring_turns{0x534913, {0x48, 0x8B, 0x8F, 0xA0, 0x01}};
constexpr CodeSite ring_rests{0x534BA1, {0x48, 0x8B, 0x47, 0x48, 0x66}};
constexpr CodeSite ring_placed_at_rest{0x534C17, {0x48, 0x8B, 0x8F, 0xA0, 0x01}};
constexpr CodeSite wobble_added{0x52F318, {0xF2, 0x0F, 0x10, 0x8B, 0x18}};
constexpr CodeSite tilt_target{0x51D340, {0x80, 0x7F, 0x44, 0x00, 0x74}};
constexpr CodeSite lasers_updated{0x52EE60, {0x48, 0x8D, 0x0D, 0x19, 0x24}};
constexpr CodeSite laser_shapes_built{0x51D0CA, {0x44, 0x0F, 0x28, 0x8C, 0x24}};
constexpr CodeSite laser_cursor_projected{0x532EED, {0xF3, 0x0F, 0x59, 0xC1, 0xF3}};

constexpr std::uintptr_t held_lasers_below_frame = 0x59;
constexpr std::uintptr_t knob_snaps_below_frame = 0x79;
constexpr std::uintptr_t knob_snap_stride = 0x10;
constexpr std::int32_t no_knob_snap = 0x7FFFFFFF;

namespace lane_motion {
constexpr std::uintptr_t start = 0x1B8;
constexpr std::size_t size = 0x6C;
constexpr std::array<Field<std::int16_t>, 4> turns{{{0x1C0}, {0x200}, {0x210}, {0x220}}};
constexpr Field<std::int32_t> slide{0x1C4};
constexpr std::array<Field<double>, 3> scales{{{0x1B8}, {0x208}, {0x218}}};
}

constexpr std::size_t scroll_state_size = 0x5C;
constexpr std::size_t tilt_size = 0x30;
constexpr game::Global<std::int32_t> laser_offset{0x8869DC};
constexpr std::array lane_pads{song_layout::play::left_pad, song_layout::play::right_pad};
constexpr int plain_line = 0;
constexpr int slam = 1;
constexpr int line_tail = 2;
constexpr std::int32_t slam_hit = 1;
constexpr Field<std::uintptr_t> ring_layer{0x1A0};
constexpr Field<int> layer_id{0x8};
constexpr double ring_pixels_per_tilt = 1.1;
constexpr int ring_rest_x = 1536;
constexpr float ring_rest_y = 1066.0F;

constexpr const char* place_layer = "XCd229cc00002e";

using PlaceLayer = int (*)(int layer, const float* position);

struct Ring {
    std::uintptr_t tail = 0;
    std::uintptr_t display = 0;
};

using LaneMotion = std::array<std::uint8_t, lane_motion::size>;
using HeldLasers = std::array<std::uintptr_t, 2>;

bool g_second = false;
Ring g_ring;
float g_wobble = 0.0F;
LaneMotion g_motion_now{};
PlaceLayer g_place_layer = nullptr;
std::int32_t g_tilt_now = 0;
std::int32_t g_tilt_next = 0;
std::int32_t g_laser_tick = 0;
std::array<float, lane_pads.size()> g_cursor_fractions{};
HeldLasers g_held_lasers{};
SavedBytes<lane_motion::size> g_motion;
SavedBytes<lane_pads.size() * song_layout::lasers::lane_stride> g_lanes;
SavedBytes<scroll_state_size> g_scroll_state;
SavedBytes<tilt_size> g_tilt;
SavedBytes<sizeof(std::int64_t)> g_turned_angle;

std::uintptr_t lasers_of(std::uintptr_t play)
{
    return song_layout::play::lasers.get(play);
}

void on_cursor_filter(safetyhook::Context& ctx)
{
    if (g_second) {
        ctx.xmm12 = {};
        ctx.rip = game::address(hold_glow);
    }
}

void on_hit_effect_countdown(safetyhook::Context& ctx)
{
    if (g_second) {
        ctx.rip = game::address(after_hit_effect_countdown);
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
        move_tick(ctx.rcx, 1);
    }
}

template <typename T> T motion_now(const Field<T>& field)
{
    return read<T>(address_of(g_motion_now.data()) + field.offset - lane_motion::start);
}

void settle_halfway(std::uintptr_t play)
{
    for (const Field<std::int16_t>& turn : lane_motion::turns) {
        turn.set(play, song_halves::halfway_turn(motion_now(turn), turn.get(play)));
    }
    for (const Field<double>& scale : lane_motion::scales) {
        scale.set(play, std::midpoint(motion_now(scale), scale.get(play)));
    }
    const Field<std::int32_t> slide = lane_motion::slide;
    slide.set(play, std::midpoint(motion_now(slide), slide.get(play)));
    const std::uintptr_t lasers = lasers_of(play);
    g_tilt_next = song_layout::lasers::tilt.get(lasers);
    song_layout::lasers::tilt.set(lasers, std::midpoint(g_tilt_now, g_tilt_next));
}

void on_spin_step_done(safetyhook::Context& ctx)
{
    if (!g_second) {
        return;
    }
    move_tick(ctx.rdi, -1);
    settle_halfway(ctx.rdi);
    ctx.rsi = g_ring.display;
    ctx.rip = g_ring.tail;
}

void on_ring_turns(safetyhook::Context& ctx)
{
    if (!g_second) {
        g_ring = {.tail = game::address(ring_turns.rva), .display = ctx.rsi};
    }
}

void on_ring_rests(safetyhook::Context& ctx)
{
    if (!g_second) {
        g_ring = {.tail = game::address(ring_rests.rva), .display = ctx.rsi};
    }
}

float ring_x(std::int32_t tilt)
{
    return static_cast<float>(ring_rest_x + static_cast<int>(tilt * ring_pixels_per_tilt));
}

void on_ring_placed_at_rest(safetyhook::Context& ctx)
{
    if (g_second) {
        const std::array position{std::midpoint(ring_x(g_tilt_now), ring_x(g_tilt_next)), ring_rest_y};
        g_place_layer(layer_id.get(ring_layer.get(ctx.rdi)), position.data());
    }
}

void on_wobble_added(safetyhook::Context& ctx)
{
    const float angle = ctx.xmm8.f32[0];
    const float wobble = ctx.xmm0.f32[0] - angle;
    if (g_second) {
        ctx.xmm0.f32[0] = angle + std::midpoint(g_wobble, wobble);
    } else {
        g_wobble = wobble;
    }
}

std::int32_t laser_tick(std::uintptr_t play)
{
    return song_layout::work::tick.get(song_layout::play::work.get(play)) - laser_offset.get();
}

struct Section {
    std::size_t lane = 0;
    int kind = 0;
    std::int32_t slam_result = 0;
    song_halves::LaserLine line{};

    [[nodiscard]] bool is_line() const { return kind == plain_line || kind == line_tail; }
};

std::optional<std::int32_t> judged_position(const Section& section, std::int32_t tick)
{
    if (section.kind == slam) {
        return song_halves::laser_slam_position_at(section.line, tick);
    }
    return section.is_line() ? song_halves::laser_position_at(section.line, tick) : std::nullopt;
}

void for_each_section(std::uintptr_t lasers, auto visit)
{
    const std::uintptr_t sections = lasers + song_layout::lasers::sections;
    for (std::uintptr_t i = 0; i < song_layout::lasers::section_count; ++i) {
        const std::uintptr_t section = sections + i * song_layout::lasers::section_stride;
        const auto lane = static_cast<std::size_t>(song_layout::section::lane.get(section));
        if (lane < lane_pads.size()) {
            visit(Section{.lane = lane,
                .kind = song_layout::section::kind.get(section),
                .slam_result = song_layout::section::slam_result.get(section),
                .line{.start_tick = song_layout::section::start_tick.get(section),
                    .length = song_layout::section::length.get(section),
                    .start_position = song_layout::section::start_position.get(section),
                    .end_position = song_layout::section::end_position.get(section)}});
        }
    }
}

void move_lines_to_next_tick(std::uintptr_t lasers)
{
    song_layout::lasers::left_line_active.set(lasers, 0);
    song_layout::lasers::right_line_active.set(lasers, 0);
    for_each_section(lasers, [&](const Section& section) {
        if (const auto position = judged_position(section, g_laser_tick + 1)) {
            const std::uintptr_t lane_state = lasers + section.lane * song_layout::lasers::lane_stride;
            song_layout::lasers::line_position.set(lane_state, *position);
            song_layout::lasers::left_line_active.set(lane_state, 1);
        }
    });
}

void on_tilt_target(safetyhook::Context& ctx)
{
    if (g_second) {
        move_lines_to_next_tick(ctx.rdi);
    }
}

std::optional<double> cursor_position(std::uintptr_t play, const Section& section)
{
    if (section.kind == slam) {
        return section.slam_result == slam_hit ? judged_position(section, g_laser_tick) : std::nullopt;
    }
    const std::uintptr_t lane_state = lasers_of(play) + section.lane * song_layout::lasers::lane_stride;
    const bool followed = song_layout::lasers::follow_grace.get(lane_state) > 0
        && song_layout::lasers::followed_start_tick.get(lane_state) == section.line.start_tick;
    return section.is_line() && followed ? song_halves::laser_position_half_tick_after(section.line, g_laser_tick)
                                         : std::nullopt;
}

void hold_cursor(std::uintptr_t play, const Section& section)
{
    if (const auto position = cursor_position(play, section)) {
        const auto whole = static_cast<std::int32_t>(*position);
        song_layout::knob::position.set(lane_pads[section.lane].get(play), whole);
        g_cursor_fractions[section.lane] = static_cast<float>(*position - whole);
    }
}

void on_laser_cursor_projected(safetyhook::Context& ctx)
{
    if (ctx.r15 < g_cursor_fractions.size()) {
        ctx.xmm1.f32[0] += g_cursor_fractions[ctx.r15];
    }
}

void on_lasers_updated(safetyhook::Context& ctx)
{
    if (!g_second) {
        return;
    }
    g_lanes.restore();
    for_each_section(lasers_of(ctx.rbx), [&](const Section& section) { hold_cursor(ctx.rbx, section); });
}

void on_laser_shapes_built(safetyhook::Context& ctx)
{
    if (!g_second) {
        g_held_lasers = read<HeldLasers>(ctx.rbp - held_lasers_below_frame);
        return;
    }
    write(ctx.rbp - held_lasers_below_frame, g_held_lasers);
    for (std::size_t lane = 0; lane < g_held_lasers.size(); ++lane) {
        if (g_held_lasers[lane] != 0) {
            write(ctx.rbp - knob_snaps_below_frame + lane * knob_snap_stride, no_knob_snap);
        }
    }
}

constexpr std::array hooks{
    CodeHook{cursor_filter, on_cursor_filter},
    CodeHook{hit_effect_countdown, on_hit_effect_countdown},
    CodeHook{spin_step, on_spin_step},
    CodeHook{spin_step_done, on_spin_step_done},
    CodeHook{ring_turns, on_ring_turns},
    CodeHook{ring_rests, on_ring_rests},
    CodeHook{ring_placed_at_rest, on_ring_placed_at_rest},
    CodeHook{wobble_added, on_wobble_added},
    CodeHook{tilt_target, on_tilt_target},
    CodeHook{lasers_updated, on_lasers_updated},
    CodeHook{laser_shapes_built, on_laser_shapes_built},
    CodeHook{laser_cursor_projected, on_laser_cursor_projected},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install(HMODULE afp_core)
{
    g_place_layer = game::export_of<PlaceLayer>(afp_core, place_layer);
    return g_place_layer != nullptr && install_all(hooks, g_hooks);
}

void begin(std::uintptr_t play)
{
    const std::uintptr_t lasers = lasers_of(play);
    g_motion_now = read<LaneMotion>(play + lane_motion::start);
    g_tilt_now = song_layout::lasers::tilt.get(lasers);
    g_laser_tick = laser_tick(play);
    g_cursor_fractions = {};
    g_motion.save(play + lane_motion::start);
    g_lanes.save(lasers + song_layout::lasers::lanes);
    g_scroll_state.save(lasers + song_layout::lasers::scroll_state);
    const std::uintptr_t work = song_layout::play::work.get(play);
    g_tilt.save(work + song_layout::work::tilt);
    g_turned_angle.save(work + song_layout::work::turned_angle.offset);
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
    g_turned_angle.restore();
    g_cursor_fractions = {};
}

}
