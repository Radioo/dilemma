#include "games/gravity_wars/lane_halfway.h"

#include "core/saved_bytes.h"
#include "core/song_halves.h"
#include "core/units.h"
#include "games/gravity_wars/edition_hooks.h"
#include "games/gravity_wars/song_layout.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <optional>

namespace dilemma::gravity_wars::lane_halfway {

namespace {

constexpr PerEdition<CodeSite> cursor_filter{
    .gravity_wars{0x11BA27, {0x8A, 0xD8, 0x83, 0xCF, 0xFF}},
    .heavenly_haven{0x12A584, {0x8A, 0xD8, 0x83, 0xCF, 0xFF}},
};
constexpr PerEdition<std::uintptr_t> hold_glow{.gravity_wars = 0x11BC1A, .heavenly_haven = 0x12A79B};
constexpr PerEdition<CodeSite> hit_effect_countdown{
    .gravity_wars{0x11BEBC, {0x8D, 0xB5, 0xB0, 0x00, 0x00}},
    .heavenly_haven{0x12AA4B, {0x8D, 0xB3, 0xBC, 0x00, 0x00}},
};
constexpr PerEdition<std::uintptr_t> after_hit_effect_countdown{.gravity_wars = 0x11BF12, .heavenly_haven = 0x12AAA2};
constexpr PerEdition<CodeSite> spin_step{
    .gravity_wars{0x11CDC0, {0x83, 0xEC, 0x20, 0x53, 0x56}},
    .heavenly_haven{0x12BB40, {0x83, 0xEC, 0x20, 0x53, 0x56}},
};
constexpr PerEdition<CodeSite> spin_step_done{
    .gravity_wars{0x11D12D, {0x0F, 0xB7, 0x86, 0x7A, 0x01}},
    .heavenly_haven{0x12BEAD, {0x0F, 0xB7, 0x86, 0x8A, 0x01}},
};
constexpr PerEdition<CodeSite> ring_turns{
    .gravity_wars{0x11D16A, {0x0F, 0xBF, 0x96, 0x68, 0x01}},
    .heavenly_haven{0x12BEEA, {0x0F, 0xBF, 0x96, 0x78, 0x01}},
};
constexpr PerEdition<CodeSite> ring_rests{
    .gravity_wars{0x11D217, {0x8B, 0x56, 0x24, 0xDB, 0x82}},
    .heavenly_haven{0x12BF97, {0x8B, 0x56, 0x24, 0xDB, 0x82}},
};
constexpr PerEdition<CodeSite> ring_placed_at_rest{
    .gravity_wars{0x11D25F, {0xD9, 0xE8, 0x8B, 0x8E, 0x0C}},
    .heavenly_haven{0x12BFDF, {0xD9, 0xE8, 0x8B, 0x8E, 0x18}},
};
constexpr PerEdition<CodeSite> wobble_added{
    .gravity_wars{0x11A58E, {0xDD, 0x85, 0x70, 0x01, 0x00}},
    .heavenly_haven{0x128CF0, {0xDD, 0x85, 0x80, 0x01, 0x00}},
};
constexpr PerEdition<CodeSite> tilt_target{
    .gravity_wars{0x10C609, {0x33, 0xC0, 0x38, 0x47, 0x2C}},
    .heavenly_haven{0x118900, {0x33, 0xC0, 0x38, 0x45, 0x34}},
};
constexpr PerEdition<CodeSite> lasers_updated{
    .gravity_wars{0x11A162, {0x8B, 0x4D, 0x30, 0x8B, 0x55}},
    .heavenly_haven{0x1288BA, {0x8B, 0x4D, 0x30, 0x8B, 0x55}},
};
constexpr PerEdition<CodeSite> laser_shapes_built{
    .gravity_wars{0x10C45A, {0x33, 0xF6, 0x8D, 0x5C, 0x24}},
    .heavenly_haven{0x11871C, {0x33, 0xF6, 0x8D, 0x7C, 0x24}},
};

constexpr PerEdition<CodeSite> laser_cursor_projected{
    .gravity_wars{0x11C6CA, {0xD9, 0xEE, 0xD9, 0x5C, 0x24}},
    .heavenly_haven{0x12B3AA, {0xD9, 0xEE, 0xD9, 0x5C, 0x24}},
};

constexpr std::uintptr_t held_lasers_on_stack = 0x60;
constexpr std::uintptr_t knob_snaps_on_stack = 0x78;
constexpr std::uintptr_t knob_snap_stride = 0xC;
constexpr std::int32_t no_knob_snap = 0x7FFFFFFF;

struct LaneMotionLayout {
    std::uintptr_t start;
    std::size_t size;
    std::array<Field<std::int16_t>, 4> turns;
    Field<std::int32_t> slide;
    std::array<Field<double>, 3> scales;
};

constexpr std::size_t largest_lane_motion_size = 0x74;
constexpr std::size_t largest_lanes_size = 0xB0;
constexpr PerEdition<LaneMotionLayout> lane_motion{
    .gravity_wars{.start = 0x118,
        .size = 0x70,
        .turns{{{0x120}, {0x158}, {0x168}, {0x178}}},
        .slide{0x124},
        .scales{{{0x118}, {0x160}, {0x170}}}},
    .heavenly_haven{.start = 0x128,
        .size = largest_lane_motion_size,
        .turns{{{0x130}, {0x168}, {0x178}, {0x188}}},
        .slide{0x134},
        .scales{{{0x128}, {0x170}, {0x180}}}},
};
constexpr std::size_t scroll_state_size = 0x44;
constexpr std::size_t tilt_size = 0x34;
constexpr Field<float> wobble_angle{0x18};
constexpr PerEdition<Field<float>> wobbled_angle{.gravity_wars{0x24}, .heavenly_haven{0x14}};
constexpr PerEdition<game::Global<std::int32_t>> laser_offset{.gravity_wars{0x8143CF0}, .heavenly_haven{0x81CCDF8}};
constexpr std::array lane_pads{song_layout::play::left_pad, song_layout::play::right_pad};
constexpr int plain_line = 0;
constexpr int slam = 1;
constexpr int line_tail = 2;
constexpr std::int32_t slam_hit = 1;
constexpr PerEdition<Field<std::uintptr_t>> ring_layer{.gravity_wars{0x10C}, .heavenly_haven{0x118}};
constexpr Field<int> layer_id{0x4};
constexpr double ring_pixels_per_tilt = 1.1;
constexpr int ring_rest_x = 1024;
constexpr float ring_rest_y = 756.0F;

constexpr Field<float> cursor_x{0x48};
constexpr PerEdition<Field<std::uint32_t>> cursor_lane{.gravity_wars{0x18}, .heavenly_haven{0x14}};
constexpr float cursor_x_per_position = 0.4F / 63.5F;
constexpr Field<std::uint32_t> width_lane{0x2C};
constexpr Field<std::uintptr_t> laser_widths{0x1BC};
constexpr std::uintptr_t first_laser_width = 0xA8;

using PlaceLayer = int(__cdecl*)(int layer, const float* position);

struct Ring {
    std::uintptr_t tail = 0;
    std::uintptr_t display = 0;
};

using LaneMotion = std::array<std::uint8_t, largest_lane_motion_size>;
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
SavedBytes<largest_lane_motion_size> g_motion;
SavedBytes<largest_lanes_size> g_lanes;
SavedBytes<scroll_state_size> g_scroll_state;
SavedBytes<tilt_size> g_tilt;

std::uintptr_t lasers_of(std::uintptr_t play)
{
    return song_layout::play::lasers.get(play);
}

void on_cursor_filter(safetyhook::Context& ctx)
{
    if (g_second) {
        ctx.eip = game::address(*hold_glow);
    }
}

void on_hit_effect_countdown(safetyhook::Context& ctx)
{
    if (g_second) {
        ctx.edi = 1;
        ctx.eip = game::address(*after_hit_effect_countdown);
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
    return read<T>(address_of(g_motion_now.data()) + field.offset - lane_motion->start);
}

void settle_halfway(std::uintptr_t play)
{
    for (const Field<std::int16_t>& turn : lane_motion->turns) {
        turn.set(play, song_halves::halfway_turn(motion_now(turn), turn.get(play)));
    }
    for (const Field<double>& scale : lane_motion->scales) {
        scale.set(play, std::midpoint(motion_now(scale), scale.get(play)));
    }
    const Field<std::int32_t> slide = lane_motion->slide;
    slide.set(play, std::midpoint(motion_now(slide), slide.get(play)));
    const std::uintptr_t lasers = lasers_of(play);
    g_tilt_next = song_layout::lasers::tilt->get(lasers);
    song_layout::lasers::tilt->set(lasers, std::midpoint(g_tilt_now, g_tilt_next));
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
        g_ring = {.tail = game::address(ring_turns->rva), .display = ctx.ebx};
    }
}

void on_ring_rests(safetyhook::Context& ctx)
{
    if (!g_second) {
        g_ring = {.tail = game::address(ring_rests->rva), .display = ctx.ebx};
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
        g_place_layer(layer_id.get(ring_layer->get(ctx.esi)), position.data());
    }
}

void on_wobble_added(safetyhook::Context& ctx)
{
    const std::uintptr_t tilt = song_layout::play::work.get(ctx.ebp) + *song_layout::work::tilt;
    const float angle = wobble_angle.get(tilt);
    const float wobble = wobbled_angle->get(ctx.esp) - angle;
    if (g_second) {
        wobbled_angle->set(ctx.esp, angle + std::midpoint(g_wobble, wobble));
    } else {
        g_wobble = wobble;
    }
}

std::int32_t laser_tick(std::uintptr_t play)
{
    return song_layout::work::tick.get(song_layout::play::work.get(play)) - laser_offset->get();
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
    const std::uintptr_t sections = lasers + *song_layout::lasers::sections;
    for (std::uintptr_t i = 0; i < *song_layout::lasers::section_count; ++i) {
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
    song_layout::lasers::left_line_active->set(lasers, 0);
    song_layout::lasers::right_line_active->set(lasers, 0);
    for_each_section(lasers, [&](const Section& section) {
        if (const auto position = judged_position(section, g_laser_tick + 1)) {
            const std::uintptr_t lane_state = lasers + section.lane * *song_layout::lasers::lane_stride;
            song_layout::lasers::line_position->set(lane_state, *position);
            song_layout::lasers::left_line_active->set(lane_state, 1);
        }
    });
}

void on_tilt_target(safetyhook::Context& ctx)
{
    if (g_second) {
        move_lines_to_next_tick(running_edition() == Edition::heavenly_haven ? ctx.ebp : ctx.edi);
    }
}

std::optional<double> cursor_position(std::uintptr_t play, const Section& section)
{
    if (section.kind == slam) {
        return section.slam_result == slam_hit ? judged_position(section, g_laser_tick) : std::nullopt;
    }
    const std::uintptr_t lane_state = lasers_of(play) + section.lane * *song_layout::lasers::lane_stride;
    const bool followed = song_layout::lasers::follow_grace.get(lane_state) > 0
        && song_layout::lasers::followed_start_tick->get(lane_state) == section.line.start_tick;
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

float laser_width(const safetyhook::Context& ctx)
{
    if (running_edition() == Edition::gravity_wars) {
        return 1.0F;
    }
    const std::uintptr_t widths = laser_widths.get(ctx.ebp) + first_laser_width;
    return read<float>(widths + width_lane.get(ctx.esp) * sizeof(float)) / 2;
}

void on_laser_cursor_projected(safetyhook::Context& ctx)
{
    const std::uint32_t lane = cursor_lane->get(ctx.esp);
    if (lane < g_cursor_fractions.size()) {
        const float moved = g_cursor_fractions[lane] * laser_width(ctx) * cursor_x_per_position;
        cursor_x.set(ctx.esp, cursor_x.get(ctx.esp) + moved);
    }
}

void on_lasers_updated(safetyhook::Context& ctx)
{
    if (!g_second) {
        return;
    }
    g_lanes.restore();
    for_each_section(lasers_of(ctx.ebp), [&](const Section& section) { hold_cursor(ctx.ebp, section); });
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

constexpr std::array hooks{
    EditionHook{cursor_filter, on_cursor_filter},
    EditionHook{hit_effect_countdown, on_hit_effect_countdown},
    EditionHook{spin_step, on_spin_step},
    EditionHook{spin_step_done, on_spin_step_done},
    EditionHook{ring_turns, on_ring_turns},
    EditionHook{ring_rests, on_ring_rests},
    EditionHook{ring_placed_at_rest, on_ring_placed_at_rest},
    EditionHook{wobble_added, on_wobble_added},
    EditionHook{tilt_target, on_tilt_target},
    EditionHook{lasers_updated, on_lasers_updated},
    EditionHook{laser_shapes_built, on_laser_shapes_built},
    EditionHook{laser_cursor_projected, on_laser_cursor_projected},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install(HMODULE libafp)
{
    g_place_layer = game::export_of<PlaceLayer>(libafp, "afp_layer_set_position");
    return g_place_layer != nullptr && edition_hooks::install(hooks, g_hooks);
}

void begin(std::uintptr_t play)
{
    const std::uintptr_t lasers = lasers_of(play);
    g_motion_now = read<LaneMotion>(play + lane_motion->start);
    g_tilt_now = song_layout::lasers::tilt->get(lasers);
    g_laser_tick = laser_tick(play);
    g_cursor_fractions = {};
    g_motion.save(play + lane_motion->start, lane_motion->size);
    g_lanes.save(lasers + song_layout::lasers::lanes, lane_pads.size() * *song_layout::lasers::lane_stride);
    g_scroll_state.save(lasers + *song_layout::lasers::scroll_state);
    g_tilt.save(song_layout::play::work.get(play) + *song_layout::work::tilt);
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
    g_cursor_fractions = {};
}

}
