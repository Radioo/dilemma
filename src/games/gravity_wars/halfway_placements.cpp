#include "games/gravity_wars/halfway_placements.h"

#include "core/approach.h"
#include "core/memory.h"
#include "core/menu_poses.h"
#include "games/gravity_wars/field_pose.h"
#include "games/gravity_wars/menu_motion.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace dilemma::gravity_wars::halfway_placements {

namespace {

using register_calls::RecordedCall;

constexpr std::uintptr_t place_layer_slot = 0x20;
constexpr std::size_t most_placements = 48;

struct Placement {
    std::uintptr_t object = 0;
    std::uintptr_t function = 0;
    RecordedCall halfway;
    RecordedCall shown;
};

struct Position {
    int x;
    int y;
};

std::array<Placement, most_placements> g_placements;
std::size_t g_placement_count = 0;
std::array<FieldPose, 2> g_strip;
bool g_shown_ahead = false;

std::span<Placement> placements()
{
    return std::span{g_placements}.first(g_placement_count);
}

void add(const Placement& placement)
{
    if (g_placement_count < g_placements.size()) {
        g_placements[g_placement_count] = placement;
        ++g_placement_count;
    }
}

std::uintptr_t argument(int value)
{
    return static_cast<std::uintptr_t>(value);
}

void add_layer(std::uintptr_t layer, const Position& halfway, const Position& shown)
{
    const auto table = read<std::uintptr_t>(layer);
    add({.object = layer,
        .function = read<std::uintptr_t>(table + place_layer_slot),
        .halfway = {.ecx = layer, .first = argument(halfway.x), .second = argument(halfway.y)},
        .shown = {.ecx = layer, .first = argument(shown.x), .second = argument(shown.y)}});
}

namespace map {

constexpr CodeSite cursor_placed{0xF8DA7, {0x56, 0x8B, 0xC8, 0x8B, 0x42}};
constexpr CodeSite item_placed{0xF8FAD, {0x52, 0xE8, 0xFD, 0x1E, 0x00}};
constexpr std::uintptr_t place_item = 0xFAEB0;
constexpr std::uintptr_t refresh_item_label = 0xFAF20;
constexpr Field<std::int32_t> cursor_target_x{0xC0C};
constexpr Field<std::int32_t> cursor_target_y{0xC10};
constexpr Field<std::int32_t> wheel_target{0xC20};
constexpr Field<float> wheel_position{0xC24};
constexpr int wheel_positions = 2520;
constexpr double wheel_settled = 1.0 / 15.0;
constexpr Field<float> stack_opacity{0x0};
constexpr Field<double> stack_place{0x2C};

void on_cursor_placed(safetyhook::Context& ctx)
{
    const Position shown{.x = static_cast<int>(ctx.ebx), .y = static_cast<int>(ctx.esi)};
    const std::optional<int> x = menu_poses::halfway_through_next_halving(cursor_target_x.get(ctx.ebp), shown.x);
    const std::optional<int> y = menu_poses::halfway_through_next_halving(cursor_target_y.get(ctx.ebp), shown.y);
    if (x || y) {
        add_layer(ctx.eax, {.x = x.value_or(shown.x), .y = y.value_or(shown.y)}, shown);
    }
}

void on_item_placed(safetyhook::Context& ctx)
{
    const double past_target
        = -gap_round_wheel(wheel_target.get(ctx.ebp), wheel_position.get(ctx.ebp), wheel_positions);
    if (std::abs(past_target) < wheel_settled) {
        return;
    }
    const double place = menu_poses::wheel_place_halfway(stack_place.get(ctx.esp), past_target);
    const menu_poses::WheelPose halfway = menu_poses::wheel_pose(place);
    add({.object = ctx.esi,
        .function = game::address(place_item),
        .halfway = {.esi = ctx.esi,
            .edi = argument(halfway.y),
            .first = argument(halfway.x),
            .second = std::bit_cast<std::uintptr_t>(halfway.opacity)},
        .shown = {.esi = ctx.esi,
            .edi = ctx.edi,
            .first = ctx.edx,
            .second = std::bit_cast<std::uintptr_t>(stack_opacity.get(ctx.esp))}});
    const RecordedCall refresh{.esi = ctx.esi};
    add({.object = ctx.esi, .function = game::address(refresh_item_label), .halfway = refresh, .shown = refresh});
}

}

namespace drawn_cards {

constexpr CodeSite card_placed{0x48D51, {0x8B, 0x45, 0x20, 0x52, 0x8B}};
constexpr Field<std::int32_t> slide_frame{0x34};
constexpr Field<std::int32_t> card_offset{0xC};
constexpr int slide_frames = 6;

void on_card_placed(safetyhook::Context& ctx)
{
    if (slide_frame.get(ctx.edi) >= slide_frames) {
        return;
    }
    const Position shown{.x = static_cast<int>(ctx.edx), .y = read<std::int32_t>(ctx.esp)};
    add_layer(ctx.esi, {.x = shown.x + card_offset.get(ctx.ebx) / (2 * slide_frames), .y = shown.y}, shown);
}

}

namespace name_entry {

constexpr CodeSite board_placed{0xFBBE4, {0x8B, 0x0D, 0x90, 0xFF, 0x14}};
constexpr game::Global<Position> board_at_rest{0x814FF78};
constexpr game::Global<Position> board{0x814FF90};
constexpr std::size_t most_slides = 20;

struct Slide {
    std::array<std::int32_t, 4> distances;
    std::int32_t frame;
    std::int32_t length;
};

using Slides = std::array<Slide, most_slides>;
constexpr game::Global<Slides> slides{0x814FD98};
constexpr double half_a_frame_before_next = 0.5;

void on_board_placed(safetyhook::Context& ctx)
{
    Position halfway = board_at_rest.get();
    bool moves = false;
    for (const Slide& slide : slides.get()) {
        if (slide.length == 0) {
            continue;
        }
        const double share = menu_poses::eased_share(slide.frame - half_a_frame_before_next, slide.length);
        halfway.x += static_cast<int>(slide.distances[0] * share);
        halfway.y += static_cast<int>(slide.distances[1] * share);
        moves = true;
    }
    if (moves) {
        add_layer(ctx.eax, halfway, board.get());
    }
}

}

namespace announcements {

constexpr CodeSite frame_counted{0x4A643, {0x01, 0xB3, 0xAC, 0x00, 0x00}};
constexpr Field<std::int32_t> frame{0xAC};
constexpr Field<std::uintptr_t> entering_text{0xA4};
constexpr Field<std::uintptr_t> leaving_text{0xA8};
constexpr Field<float> text_x{0xC};

FieldPose pose_of(std::uintptr_t text, float halfway)
{
    return {.object = text, .field = text_x, .halfway = halfway, .shown = text_x.get(text)};
}

void on_frame_counted(safetyhook::Context& ctx)
{
    const std::optional<menu_poses::StripOffsets> offsets = menu_poses::strip_halfway(frame.get(ctx.ebx));
    if (offsets) {
        g_strip = {pose_of(entering_text.get(ctx.ebx), offsets->entering),
            pose_of(leaving_text.get(ctx.ebx), offsets->leaving)};
    }
}

}

namespace payment_cursor {

constexpr CodeSite cursor_placed{0x928C3, {0xFF, 0xD0, 0x8B, 0xCB, 0xE8}};
constexpr Field<std::int32_t> chosen{0xE0};
constexpr std::uintptr_t first_rest_y = 0xB4;
constexpr std::uintptr_t rest_stride = 8;

void on_cursor_placed(safetyhook::Context& ctx)
{
    const auto shown = read<Position>(ctx.esp);
    const std::uintptr_t rest = ctx.ebx + first_rest_y + static_cast<std::uintptr_t>(chosen.get(ctx.ebx)) * rest_stride;
    const std::optional<int> y = menu_poses::halfway_through_next_halving(read<std::int32_t>(rest), shown.y);
    if (y) {
        add_layer(ctx.ecx, {.x = shown.x, .y = *y}, shown);
    }
}

}

namespace skill_pages {

constexpr CodeSite pages_moved{0x146615, {0x83, 0xBD, 0xF0, 0x00, 0x00}};
constexpr Field<float> target_position{0xF4};
constexpr Field<float> position{0xF8};
constexpr Field<std::array<std::uintptr_t, 5>> pages{0xD8};
constexpr Field<float> page_x{0xB0};
constexpr Approach approach{.kept_per_frame = 0.7, .step_limit = 120.0};
constexpr double settled = 1.0;

void on_pages_moved(safetyhook::Context& ctx)
{
    const double gap = target_position.get(ctx.ebp) - position.get(ctx.ebp);
    if (std::abs(gap) <= settled) {
        return;
    }
    const double ahead = gap - gap_half_a_frame_after(approach, gap);
    for (const std::uintptr_t page : pages.get(ctx.ebp)) {
        const float shown = page_x.get(page);
        menu_motion::slide(
            {.object = page, .field = page_x, .halfway = static_cast<float>(shown - ahead), .shown = shown});
    }
}

}

struct Hook {
    CodeSite site;
    safetyhook::MidHookFn callback;
};

constexpr std::array hooks{
    Hook{map::cursor_placed, map::on_cursor_placed},
    Hook{map::item_placed, map::on_item_placed},
    Hook{drawn_cards::card_placed, drawn_cards::on_card_placed},
    Hook{name_entry::board_placed, name_entry::on_board_placed},
    Hook{announcements::frame_counted, announcements::on_frame_counted},
    Hook{payment_cursor::cursor_placed, payment_cursor::on_cursor_placed},
    Hook{skill_pages::pages_moved, skill_pages::on_pages_moved},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

void show(RecordedCall Placement::* call, float FieldPose::* value)
{
    for (const Placement& placement : placements()) {
        if (placement.object != 0) {
            register_calls::eax_of_recorded_call(placement.function, placement.*call);
        }
    }
    write_poses(g_strip, value);
}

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

void start_frame()
{
    g_placement_count = 0;
    g_strip = {};
    g_shown_ahead = false;
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    forget_objects_in(placements(), block, size);
    forget_objects_in(std::span<FieldPose>{g_strip}, block, size);
}

void show_half_a_frame_ahead()
{
    show(&Placement::halfway, &FieldPose::halfway);
    g_shown_ahead = true;
}

void show_frame_again()
{
    if (g_shown_ahead) {
        show(&Placement::shown, &FieldPose::shown);
        g_shown_ahead = false;
    }
}

}
