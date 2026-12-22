#include "games/vivid_wave/halfway_placements.h"

#include "core/field_pose.h"
#include "core/memory.h"
#include "core/menu_poses.h"
#include "core/temporarily.h"
#include "games/vivid_wave/code_hooks.h"
#include "games/vivid_wave/sprite_layout.h"
#include "games/vivid_wave/sprite_points.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <numeric>
#include <optional>
#include <span>
#include <vector>

namespace dilemma::vivid_wave::halfway_placements {

namespace {

using menu_poses::Point;
using sprite_points::place;
using sprite_points::point_of;

constexpr double half_a_frame = 0.5;

namespace cursors {

constexpr CodeSite mode_cursor_steps{0x3F25FD, {0x8B, 0x88, 0x00, 0x02, 0x00}};
constexpr CodeSite payment_cursor_steps{0x3F5349, {0x8B, 0x88, 0x00, 0x02, 0x00}};
constexpr CodeSite room_cursor_steps{0x55A210, {0x8B, 0x88, 0x00, 0x02, 0x00}};
constexpr Field<std::uintptr_t> mode_cursor{0x80};
constexpr Field<std::uintptr_t> payment_cursor{0x78};
constexpr Field<std::uintptr_t> room_cursor{0x3548};
constexpr double pixels_per_frame = 90.0;

struct Walk {
    std::uint32_t layer = 0;
    std::uint32_t cursor_clip = 0;
    std::uint32_t target_clip = 0;
    Point target{};
};

std::vector<Walk> g_walks;

void record(std::uintptr_t cursor, std::uintptr_t target)
{
    const std::uint32_t target_clip = sprite_layout::clip_of_handle.get(target);
    if (const std::optional<Point> point = point_of(target_clip)) {
        g_walks.push_back({.layer = sprite_layout::layer.get(cursor),
            .cursor_clip = sprite_layout::clip.get(cursor),
            .target_clip = target_clip,
            .target = *point});
    }
}

void on_mode_cursor_steps(safetyhook::Context& ctx)
{
    record(mode_cursor.get(ctx.rbx), ctx.rax);
}

void on_payment_cursor_steps(safetyhook::Context& ctx)
{
    record(payment_cursor.get(ctx.rbx), ctx.rax);
}

void on_room_cursor_steps(safetyhook::Context& ctx)
{
    record(room_cursor.get(ctx.rbx), ctx.rax);
}

void show_halfway(const Walk& walk)
{
    const std::optional<Point> shown = point_of(walk.cursor_clip);
    const std::optional<Point> target_halfway = point_of(walk.target_clip);
    if (!shown || !target_halfway) {
        return;
    }
    const Point halfway = menu_poses::walking_cursor_halfway({.shown = *shown,
        .target = walk.target,
        .target_halfway = *target_halfway,
        .pixels_per_frame = pixels_per_frame});
    if (halfway != *shown) {
        place(walk.layer, halfway);
    }
}

}

namespace bonus_rows {

constexpr CodeSite rows_placed{0x160010, {0x40, 0x53, 0x55, 0x48, 0x83}};
constexpr CodeSite row_placed{0x160174, {0x03, 0x93, 0x98, 0x04, 0x00}};
constexpr Field<std::int32_t> frame{0x4C};
constexpr Field<float> scroll{0x5C};
constexpr double farthest = 3000.0;

std::uintptr_t g_list = 0;
float g_scroll_shown = 0.0F;
bool g_replaying = false;

void on_rows_placed(safetyhook::Context& ctx)
{
    if (!g_replaying) {
        g_list = ctx.rcx;
        g_scroll_shown = scroll.get(ctx.rcx);
    }
}

void on_row_placed(safetyhook::Context& ctx)
{
    if (!g_replaying) {
        return;
    }
    const int frames_left = static_cast<int>(ctx.r14) - frame.get(ctx.rbx);
    const menu_poses::RowPose halfway = menu_poses::entering_row(frames_left - half_a_frame, farthest);
    ctx.rdx = static_cast<std::uint32_t>(halfway.distance);
    ctx.rdi = static_cast<std::uint32_t>(halfway.opacity_percent);
}

void show_halfway()
{
    if (g_list == 0) {
        return;
    }
    const Temporarily halfway_scroll{scroll, g_list, std::midpoint(g_scroll_shown, scroll.get(g_list))};
    g_replaying = true;
    game::Function<void (*)(std::uintptr_t)>{rows_placed.rva}.get()(g_list);
    g_replaying = false;
}

}

namespace loading_panel {

constexpr CodeSite panel_rises{0x445E69, {0xBA, 0x1D, 0x02, 0x00, 0x00}};
constexpr int panel_x = 541;
constexpr menu_poses::RisingPanel panel{.rest_y = 1088, .per_frame = 41.6};

struct Rise {
    std::uint32_t layer = 0;
    int y = 0;
};

std::optional<Rise> g_rise;

void on_panel_rises(safetyhook::Context& ctx)
{
    g_rise = {.layer = sprite_layout::layer.get(ctx.rax), .y = static_cast<int>(ctx.r11)};
}

void show_halfway()
{
    if (!g_rise) {
        return;
    }
    if (const std::optional<int> y = menu_poses::rising_panel_halfway(g_rise->y, panel)) {
        place(g_rise->layer, {.x = panel_x, .y = *y});
    }
}

}

namespace skill_levels {

constexpr CodeSite panel_updated{0x448CF0, {0x48, 0x89, 0x5C, 0x24, 0x10}};
constexpr Field<std::uintptr_t> sprites{0x18};
constexpr Field<float> speed{0x150};
constexpr Field<Point> target{0x154};

struct Panel {
    std::uintptr_t object = 0;
};

std::vector<Panel> g_panels;

void on_panel_updated(safetyhook::Context& ctx)
{
    g_panels.push_back({ctx.rcx});
}

void show_halfway(const Panel& panel)
{
    if (panel.object == 0 || sprites.get(panel.object) == 0) {
        return;
    }
    const auto sprite = read<std::uintptr_t>(sprites.get(panel.object));
    const std::optional<Point> shown = sprite == 0 ? std::nullopt : point_of(sprite_layout::clip.get(sprite));
    if (!shown) {
        return;
    }
    const Point halfway = menu_poses::braking_panel_halfway(
        {.shown = *shown, .target = target.get(panel.object), .speed = speed.get(panel.object)});
    if (halfway != *shown) {
        place(sprite_layout::layer.get(sprite), halfway);
    }
}

}

constexpr std::array hooks{
    CodeHook{cursors::mode_cursor_steps, cursors::on_mode_cursor_steps},
    CodeHook{cursors::payment_cursor_steps, cursors::on_payment_cursor_steps},
    CodeHook{cursors::room_cursor_steps, cursors::on_room_cursor_steps},
    CodeHook{bonus_rows::rows_placed, bonus_rows::on_rows_placed},
    CodeHook{bonus_rows::row_placed, bonus_rows::on_row_placed},
    CodeHook{loading_panel::panel_rises, loading_panel::on_panel_rises},
    CodeHook{skill_levels::panel_updated, skill_levels::on_panel_updated},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

void start_frame()
{
    cursors::g_walks.clear();
    bonus_rows::g_list = 0;
    loading_panel::g_rise.reset();
    skill_levels::g_panels.clear();
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    forget_objects_in(std::span{skill_levels::g_panels}, block, size);
    if (bonus_rows::g_list - block < size) {
        bonus_rows::g_list = 0;
    }
}

void show_half_a_frame_ahead()
{
    std::ranges::for_each(cursors::g_walks, cursors::show_halfway);
    bonus_rows::show_halfway();
    loading_panel::show_halfway();
    std::ranges::for_each(skill_levels::g_panels, skill_levels::show_halfway);
}

}
