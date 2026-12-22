#include "games/gravity_wars/halfway_placements.h"

#include "core/approach.h"
#include "core/field_pose.h"
#include "core/memory.h"
#include "core/menu_poses.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/edition_hooks.h"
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
#include <numeric>
#include <optional>
#include <span>

namespace dilemma::gravity_wars::halfway_placements {

namespace {

using register_calls::RecordedCall;

constexpr std::uintptr_t place_layer_slot = 0x20;
constexpr std::uintptr_t color_layer_slot = 0x54;
constexpr std::size_t most_placements = 48;
constexpr double half_a_frame = 0.5;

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

RecordedCall white_with_opacity(std::uintptr_t layer, int percent)
{
    constexpr auto full = std::bit_cast<std::uintptr_t>(1.0F);
    return {.ecx = layer, .first = argument(percent), .second = full, .third = full, .fourth = full};
}

void add_opacity(std::uintptr_t layer, int halfway, int shown)
{
    const auto table = read<std::uintptr_t>(layer);
    add({.object = layer,
        .function = read<std::uintptr_t>(table + color_layer_slot),
        .halfway = white_with_opacity(layer, halfway),
        .shown = white_with_opacity(layer, shown)});
}

namespace map {

constexpr PerEdition<CodeSite> cursor_placed{
    .gravity_wars{0xF8DA7, {0x56, 0x8B, 0xC8, 0x8B, 0x42}},
    .heavenly_haven{0x10456E, {0x56, 0x8B, 0xC8, 0x8B, 0x42}},
};
constexpr PerEdition<CodeSite> item_placed{
    .gravity_wars{0xF8FAD, {0x52, 0xE8, 0xFD, 0x1E, 0x00}},
    .heavenly_haven{0x104773, {0x52, 0xE8, 0xD7, 0x1E, 0x00}},
};
constexpr PerEdition<std::uintptr_t> place_item{.gravity_wars = 0xFAEB0, .heavenly_haven = 0x106650};
constexpr PerEdition<std::uintptr_t> refresh_item_label{.gravity_wars = 0xFAF20, .heavenly_haven = 0x1066C0};
constexpr PerEdition<Field<std::int32_t>> cursor_target_x{.gravity_wars{0xC0C}, .heavenly_haven{0xC4C}};
constexpr PerEdition<Field<std::int32_t>> cursor_target_y{.gravity_wars{0xC10}, .heavenly_haven{0xC50}};
constexpr PerEdition<Field<std::int32_t>> wheel_target{.gravity_wars{0xC20}, .heavenly_haven{0xC60}};
constexpr PerEdition<Field<float>> wheel_position{.gravity_wars{0xC24}, .heavenly_haven{0xC64}};
constexpr int wheel_positions = 2520;
constexpr double wheel_settled = 1.0 / 15.0;
constexpr PerEdition<CodeSite> picture_fades{
    .gravity_wars{0xF90DF, {0x50, 0xFF, 0xD2, 0x83, 0xBD}},
    .heavenly_haven{0x1048A5, {0x50, 0xFF, 0xD2, 0x83, 0xBD}},
};
constexpr int faded_per_frame = 10;
constexpr Field<float> stack_opacity{0x0};
constexpr Field<double> stack_place{0x2C};

void on_picture_fades(safetyhook::Context& ctx)
{
    const auto percent = static_cast<int>(ctx.eax);
    if (percent > 0) {
        add_opacity(ctx.ecx, percent - faded_per_frame / 2, percent);
    }
}

void on_cursor_placed(safetyhook::Context& ctx)
{
    const Position shown{.x = static_cast<int>(ctx.ebx), .y = static_cast<int>(ctx.esi)};
    const std::optional<int> x = menu_poses::halfway_through_next_halving(cursor_target_x->get(ctx.ebp), shown.x);
    const std::optional<int> y = menu_poses::halfway_through_next_halving(cursor_target_y->get(ctx.ebp), shown.y);
    if (x || y) {
        add_layer(ctx.eax, {.x = x.value_or(shown.x), .y = y.value_or(shown.y)}, shown);
    }
}

void on_item_placed(safetyhook::Context& ctx)
{
    const double past_target
        = -gap_round_wheel(wheel_target->get(ctx.ebp), wheel_position->get(ctx.ebp), wheel_positions);
    if (std::abs(past_target) < wheel_settled) {
        return;
    }
    const double place = menu_poses::wheel_place_halfway(stack_place.get(ctx.esp), past_target);
    const menu_poses::WheelPose halfway = menu_poses::wheel_pose(place);
    add({.object = ctx.esi,
        .function = game::address(*place_item),
        .halfway = {.esi = ctx.esi,
            .edi = argument(halfway.y),
            .first = argument(halfway.x),
            .second = std::bit_cast<std::uintptr_t>(halfway.opacity)},
        .shown = {.esi = ctx.esi,
            .edi = ctx.edi,
            .first = ctx.edx,
            .second = std::bit_cast<std::uintptr_t>(stack_opacity.get(ctx.esp))}});
    const RecordedCall refresh{.esi = ctx.esi};
    add({.object = ctx.esi, .function = game::address(*refresh_item_label), .halfway = refresh, .shown = refresh});
}

}

namespace drawn_cards {

constexpr PerEdition<CodeSite> card_placed{
    .gravity_wars{0x48D51, {0x8B, 0x45, 0x20, 0x52, 0x8B}},
    .heavenly_haven{0x4F0F1, {0x8B, 0x45, 0x20, 0x52, 0x8B}},
};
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

constexpr PerEdition<CodeSite> board_placed{
    .gravity_wars{0xFBBE4, {0x8B, 0x0D, 0x90, 0xFF, 0x14}},
    .heavenly_haven{0x1074BD, {0x8B, 0x0D, 0x60, 0x0E, 0x1D}},
};
constexpr PerEdition<game::Global<Position>> board_at_rest{.gravity_wars{0x814FF78}, .heavenly_haven{0x81D0E48}};
constexpr PerEdition<game::Global<Position>> board{.gravity_wars{0x814FF90}, .heavenly_haven{0x81D0E60}};
constexpr std::size_t most_slides = 20;

struct Slide {
    std::array<std::int32_t, 4> distances;
    std::int32_t frame;
    std::int32_t length;
};

using Slides = std::array<Slide, most_slides>;
constexpr PerEdition<game::Global<Slides>> slides{.gravity_wars{0x814FD98}, .heavenly_haven{0x81D0C68}};

void on_board_placed(safetyhook::Context& ctx)
{
    Position halfway = board_at_rest->get();
    bool moves = false;
    for (const Slide& slide : slides->get()) {
        if (slide.length == 0) {
            continue;
        }
        const double share = menu_poses::eased_share(slide.frame - half_a_frame, slide.length);
        halfway.x += static_cast<int>(slide.distances[0] * share);
        halfway.y += static_cast<int>(slide.distances[1] * share);
        moves = true;
    }
    if (moves) {
        add_layer(ctx.eax, halfway, board->get());
    }
}

}

namespace announcements {

constexpr PerEdition<CodeSite> frame_counted{
    .gravity_wars{0x4A643, {0x01, 0xB3, 0xAC, 0x00, 0x00}},
    .heavenly_haven{0x50983, {0x01, 0xB3, 0xA8, 0x00, 0x00}},
};
constexpr PerEdition<Field<std::int32_t>> frame{.gravity_wars{0xAC}, .heavenly_haven{0xA8}};
constexpr PerEdition<Field<std::uintptr_t>> entering_text{.gravity_wars{0xA4}, .heavenly_haven{0xA0}};
constexpr PerEdition<Field<std::uintptr_t>> leaving_text{.gravity_wars{0xA8}, .heavenly_haven{0xA4}};
constexpr Field<float> text_x{0xC};

FieldPose pose_of(std::uintptr_t text, float halfway)
{
    return {.object = text, .field = text_x, .halfway = halfway, .shown = text_x.get(text)};
}

void on_frame_counted(safetyhook::Context& ctx)
{
    const std::optional<menu_poses::StripOffsets> offsets = menu_poses::strip_halfway(frame->get(ctx.ebx));
    if (offsets) {
        g_strip = {pose_of(entering_text->get(ctx.ebx), offsets->entering),
            pose_of(leaving_text->get(ctx.ebx), offsets->leaving)};
    }
}

}

namespace payment_cursor {

constexpr PerEdition<CodeSite> cursor_placed{
    .gravity_wars{0x928C3, {0xFF, 0xD0, 0x8B, 0xCB, 0xE8}},
    .heavenly_haven{0x95023, {0xFF, 0xD0, 0x8B, 0xCE, 0xE8}},
};
constexpr Field<std::int32_t> chosen{0xE0};
constexpr std::uintptr_t first_rest_y = 0xB4;
constexpr std::uintptr_t rest_stride = 8;

void on_cursor_placed(safetyhook::Context& ctx)
{
    const auto shown = read<Position>(ctx.esp);
    const std::uintptr_t component = running_edition() == Edition::heavenly_haven ? ctx.esi : ctx.ebx;
    const std::uintptr_t rest
        = component + first_rest_y + static_cast<std::uintptr_t>(chosen.get(component)) * rest_stride;
    const std::optional<int> y = menu_poses::halfway_through_next_halving(read<std::int32_t>(rest), shown.y);
    if (y) {
        add_layer(ctx.ecx, {.x = shown.x, .y = *y}, shown);
    }
}

}

namespace skill_pages {

constexpr PerEdition<CodeSite> pages_moved{
    .gravity_wars{0x146615, {0x83, 0xBD, 0xF0, 0x00, 0x00}},
    .heavenly_haven{not_in_this_edition},
};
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

namespace bonus_rows {

constexpr PerEdition<CodeSite> row_placed{
    .gravity_wars{0x12CFDC, {0x8B, 0x01, 0x52, 0x8B, 0x50}},
    .heavenly_haven{0x142E0C, {0x8B, 0x01, 0x52, 0x8B, 0x50}},
};
constexpr PerEdition<CodeSite> list_updated{
    .gravity_wars{0x12CD85, {0x5F, 0x5E, 0x5B, 0x83, 0xC4}},
    .heavenly_haven{0x142BBA, {0x5E, 0x5B, 0x59, 0xC2, 0x04}},
};
constexpr PerEdition<std::uintptr_t> row_stride{.gravity_wars = 0x4C0, .heavenly_haven = 0x4E0};
constexpr Field<std::int32_t> next_frame{0x34};
constexpr Field<float> scroll{0x40};
constexpr Field<std::int32_t> row_count{0x44};
constexpr Field<Position> first_row{0x48};
constexpr Field<std::uintptr_t> row_layer{0x5C};
constexpr int first_row_arrives = 60;
constexpr int frames_between_rows = 10;
constexpr int row_height = 24;
constexpr double farthest_row = 1000.0;

struct PlacedList {
    std::uintptr_t object = 0;
    float scroll = 0.0F;
};

PlacedList g_placed;

void on_row_placed(safetyhook::Context& ctx)
{
    g_placed = {.object = ctx.edi, .scroll = scroll.get(ctx.edi)};
}

Position place_of(std::uintptr_t list, int row, const menu_poses::RowPose& pose, float scrolled)
{
    const Position first = first_row.get(list);
    return {.x = first.x + pose.distance, .y = first.y + row * row_height - static_cast<int>(scrolled)};
}

void add_row(std::uintptr_t list, int row)
{
    const auto layer = row_layer.get(list + static_cast<std::uintptr_t>(row) * *row_stride);
    if (layer == 0) {
        return;
    }
    const int left_after_this = first_row_arrives + row * frames_between_rows - next_frame.get(list);
    const menu_poses::RowPose shown = menu_poses::entering_row(left_after_this + 1, farthest_row);
    const menu_poses::RowPose halfway = menu_poses::entering_row(left_after_this + half_a_frame, farthest_row);
    const float scrolled_halfway = std::midpoint(g_placed.scroll, scroll.get(list));
    if (shown != halfway || scrolled_halfway != g_placed.scroll) {
        add_layer(layer, place_of(list, row, halfway, scrolled_halfway), place_of(list, row, shown, g_placed.scroll));
        add_opacity(layer, halfway.opacity_percent, shown.opacity_percent);
    }
}

void on_list_updated(safetyhook::Context& ctx)
{
    if (ctx.edi == g_placed.object) {
        for (int row = 0; row < row_count.get(ctx.edi); ++row) {
            add_row(ctx.edi, row);
        }
    }
    g_placed = {};
}

}

namespace shutter {

constexpr PerEdition<CodeSite> shutter_falls{
    .gravity_wars{not_in_this_edition},
    .heavenly_haven{0xBE9C3, {0x52, 0x8B, 0x54, 0x24, 0x14}},
};
constexpr Field<std::int32_t> stack_x{0x10};
constexpr int fall_per_frame = 10;

void on_shutter_falls(safetyhook::Context& ctx)
{
    const Position shown{.x = stack_x.get(ctx.esp), .y = static_cast<int>(ctx.edx)};
    add_layer(ctx.ecx, {.x = shown.x, .y = shown.y + fall_per_frame / 2}, shown);
}

}

namespace stage_loading {

constexpr PerEdition<CodeSite> panel_rises{
    .gravity_wars{not_in_this_edition},
    .heavenly_haven{0xBF73A, {0x8B, 0x10, 0x8B, 0x52, 0x20}},
};
constexpr Field<std::int32_t> stack_last_frame{0x14};
constexpr int panel_x = 361;
constexpr menu_poses::RisingPanel panel{.rest_y = 680, .per_frame = 30.0};

void on_panel_rises(safetyhook::Context& ctx)
{
    const Position shown{.x = panel_x, .y = static_cast<int>(ctx.ecx)};
    const std::optional<int> y = menu_poses::rising_panel_halfway(shown.y, panel);
    if (y && static_cast<int>(ctx.esi) < stack_last_frame.get(ctx.esp)) {
        add_layer(ctx.eax, {.x = shown.x, .y = *y}, shown);
    }
}

}

constexpr std::array hooks{
    EditionHook{map::picture_fades, map::on_picture_fades},
    EditionHook{map::cursor_placed, map::on_cursor_placed},
    EditionHook{map::item_placed, map::on_item_placed},
    EditionHook{drawn_cards::card_placed, drawn_cards::on_card_placed},
    EditionHook{name_entry::board_placed, name_entry::on_board_placed},
    EditionHook{announcements::frame_counted, announcements::on_frame_counted},
    EditionHook{payment_cursor::cursor_placed, payment_cursor::on_cursor_placed},
    EditionHook{skill_pages::pages_moved, skill_pages::on_pages_moved},
    EditionHook{bonus_rows::row_placed, bonus_rows::on_row_placed},
    EditionHook{bonus_rows::list_updated, bonus_rows::on_list_updated},
    EditionHook{shutter::shutter_falls, shutter::on_shutter_falls},
    EditionHook{stage_loading::panel_rises, stage_loading::on_panel_rises},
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
    return edition_hooks::install(hooks, g_hooks);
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
