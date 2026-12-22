#include "games/vivid_wave/room_slides.h"

#include "core/approach.h"
#include "core/memory.h"
#include "core/menu_poses.h"
#include "core/room_poses.h"
#include "core/temporarily.h"
#include "games/vivid_wave/code_hooks.h"
#include "games/vivid_wave/sprite_layout.h"
#include "games/vivid_wave/sprite_points.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <array>
#include <cstdint>
#include <optional>

namespace dilemma::vivid_wave::room_slides {

namespace {

using menu_poses::Point;
using sprite_points::place;
using sprite_points::point_of;

namespace selected_card {

constexpr CodeSite steps{0x40A960, {0x48, 0x83, 0xEC, 0x28, 0x8B}};
constexpr Field<std::int32_t> slid{0x4C};
constexpr Field<float> share_per_frame{0x58};

std::uintptr_t g_card = 0;
bool g_replaying = false;

void on_steps(safetyhook::Context& ctx)
{
    if (!g_replaying) {
        g_card = ctx.rcx;
    }
}

void show_halfway()
{
    if (g_card == 0) {
        return;
    }
    const Approach approach{.kept_per_frame = 1.0 - share_per_frame.get(g_card)};
    const auto share = static_cast<float>(1.0 - gap_half_a_frame_after(approach, 1.0));
    const Temporarily shorter{share_per_frame, g_card, share};
    const Temporarily slides_back{slid, g_card, slid.get(g_card)};
    g_replaying = true;
    game::Function<void (*)(std::uintptr_t)>{steps.rva}.get()(g_card);
    g_replaying = false;
}

}

namespace card_row {

constexpr CodeSite steps{0x500A70, {0x48, 0x8B, 0xC4, 0x57, 0x41}};
constexpr std::uintptr_t first_card = 0x98;
constexpr std::uintptr_t card_size = 0x28;
constexpr std::uintptr_t cards = 11;
constexpr Field<std::uintptr_t> sprite{0x0};
constexpr Field<std::int32_t> rest{0x8};
constexpr Field<std::int32_t> destination{0xC};
constexpr Field<float> rest_scale{0x10};
constexpr Field<float> destination_scale{0x14};
constexpr Field<float> scale{0x18};
constexpr std::uintptr_t set_scale_slot = 0xD8;

using SetScale = void (*)(std::uintptr_t sprite, float scale);

std::uintptr_t g_row = 0;

void on_steps(safetyhook::Context& ctx)
{
    g_row = ctx.rcx;
}

void show_halfway(std::uintptr_t card)
{
    const std::uintptr_t shown_by = sprite.get(card);
    const std::optional<Point> shown = shown_by == 0 ? std::nullopt : point_of(sprite_layout::clip.get(shown_by));
    if (!shown) {
        return;
    }
    const auto halfway = room_poses::row_card_halfway({.shown = shown->x,
        .rest = rest.get(card),
        .destination = destination.get(card),
        .scale = scale.get(card),
        .rest_scale = rest_scale.get(card),
        .destination_scale = destination_scale.get(card)});
    if (halfway) {
        place(sprite_layout::layer.get(shown_by), {.x = halfway->x, .y = shown->y});
        read<SetScale>(read<std::uintptr_t>(shown_by) + set_scale_slot)(shown_by, halfway->scale);
    }
}

void show_halfway()
{
    for (std::uintptr_t index = 0; g_row != 0 && index < cards; ++index) {
        show_halfway(g_row + first_card + index * card_size);
    }
}

}

namespace floors {

constexpr CodeSite step{0x47D4A0, {0x48, 0x8B, 0xC4, 0x55, 0x53}};
constexpr CodeSite scroll_mark_set{0x47DC9F, {0x44, 0x8D, 0x46, 0x1E, 0xBA}};
constexpr Field<std::int32_t> selected_floor{0xF4};
constexpr Field<room_poses::Slide> slide{0xF8};
constexpr Field<std::int32_t> floor_count{0x310};
constexpr Field<std::uintptr_t> floor_list{0x318};
constexpr std::array sprites_of_floor{
    Field<std::uintptr_t>{0x8}, Field<std::uintptr_t>{0x6B0}, Field<std::uintptr_t>{0x6B8}};
constexpr int out_of_sight = 3840;
constexpr int show_frame = 0xF08;

using ChangeClip = int (*)(std::uint32_t clip, int change, int value);

ChangeClip g_change_clip = nullptr;
std::uintptr_t g_floors = 0;
std::uint32_t g_scroll_mark = 0;
bool g_mark_ahead = false;

void on_step(safetyhook::Context& ctx)
{
    g_floors = ctx.rcx;
}

void on_scroll_mark_set(safetyhook::Context& ctx)
{
    g_scroll_mark = static_cast<std::uint32_t>(ctx.rbx);
}

void set_scroll_mark(int offset)
{
    if (g_scroll_mark != 0) {
        g_change_clip(g_scroll_mark, show_frame,
            room_poses::scroll_frame({.row = selected_floor.get(g_floors), .rows = floor_count.get(g_floors)}, offset));
    }
}

void move_floor(std::uintptr_t floor, int distance)
{
    for (const Field<std::uintptr_t>& sprite_field : sprites_of_floor) {
        const std::uintptr_t sprite = sprite_field.get(floor);
        const std::optional<Point> shown = sprite == 0 ? std::nullopt : point_of(sprite_layout::clip.get(sprite));
        if (shown && shown->y != out_of_sight) {
            place(sprite_layout::layer.get(sprite), {.x = shown->x, .y = shown->y + distance});
        }
    }
}

void show_halfway()
{
    if (g_floors == 0) {
        return;
    }
    const room_poses::Slide shown = slide.get(g_floors);
    const int halfway = room_poses::slide_offset_halfway(shown);
    if (halfway == shown.offset) {
        return;
    }
    for (std::int32_t index = 0; index < floor_count.get(g_floors); ++index) {
        move_floor(
            read<std::uintptr_t>(floor_list.get(g_floors) + index * sizeof(std::uintptr_t)), halfway - shown.offset);
    }
    set_scroll_mark(halfway);
    g_mark_ahead = true;
}

void show_frame_again()
{
    if (g_mark_ahead && g_floors != 0) {
        set_scroll_mark(slide.get(g_floors).offset);
    }
    g_mark_ahead = false;
}

}

constexpr std::array hooks{
    CodeHook{selected_card::steps, selected_card::on_steps},
    CodeHook{card_row::steps, card_row::on_steps},
    CodeHook{floors::step, floors::on_step},
    CodeHook{floors::scroll_mark_set, floors::on_scroll_mark_set},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

void forget_in(std::uintptr_t& object, std::uintptr_t block, std::size_t size)
{
    if (object - block < size) {
        object = 0;
    }
}

}

bool install(HMODULE afp_core)
{
    floors::g_change_clip = game::export_of<floors::ChangeClip>(afp_core, "XCd229cc000071");
    return floors::g_change_clip != nullptr && install_all(hooks, g_hooks);
}

void start_frame()
{
    selected_card::g_card = 0;
    card_row::g_row = 0;
    floors::g_floors = 0;
    floors::g_scroll_mark = 0;
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    forget_in(selected_card::g_card, block, size);
    forget_in(card_row::g_row, block, size);
    forget_in(floors::g_floors, block, size);
}

void show_half_a_frame_ahead()
{
    selected_card::show_halfway();
    card_row::show_halfway();
    floors::show_halfway();
}

void show_frame_again()
{
    floors::show_frame_again();
}

}
