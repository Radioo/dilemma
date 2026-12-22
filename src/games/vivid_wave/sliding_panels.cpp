#include "games/vivid_wave/sliding_panels.h"

#include "core/memory.h"
#include "core/menu_poses.h"
#include "games/vivid_wave/code_hooks.h"
#include "games/vivid_wave/sprite_layout.h"
#include "games/vivid_wave/sprite_points.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <array>
#include <cstdint>
#include <optional>

namespace dilemma::vivid_wave::sliding_panels {

namespace {

using menu_poses::Point;
using sprite_points::place;
using sprite_points::point_of;

namespace song_information {

constexpr CodeSite clip_placed{0x426B06, {0xF3, 0x0F, 0x58, 0xC7, 0xF3}};
constexpr Field<std::uintptr_t> sprites{0x58};
constexpr Field<std::int32_t> target_y{0x52C};
constexpr game::Function<std::uintptr_t (*)(std::uintptr_t, int)> sprite_at{0x64AAA0};
constexpr game::Function<void (*)(std::uintptr_t, int, int)> set_clip_position{0x23F380};
constexpr int sprites_on_clip = 3;
constexpr float rounding = 0.5F;
constexpr int pixels_per_frame = 40;
constexpr int hidden_y = -500;
constexpr int shown_y = 189;

struct Slide {
    std::uintptr_t panel = 0;
    std::uintptr_t clip_handle = 0;
    Point clip{};
};

std::optional<Slide> g_slide;

void on_clip_placed(safetyhook::Context& ctx)
{
    g_slide = {.panel = ctx.rbx,
        .clip_handle = ctx.rcx,
        .clip{.x = static_cast<int>(ctx.xmm0.f32[0] + rounding), .y = static_cast<int>(ctx.r8)}};
}

void show_halfway()
{
    if (!g_slide) {
        return;
    }
    const std::optional<int> y = menu_poses::sliding_panel_halfway({.y = g_slide->clip.y,
        .target = target_y.get(g_slide->panel),
        .per_frame = pixels_per_frame,
        .lowest = hidden_y,
        .highest = shown_y});
    if (!y) {
        return;
    }
    for (int index = 0; index < sprites_on_clip; ++index) {
        const std::uintptr_t sprite = sprite_at.get()(g_slide->panel + sprites.offset, index);
        const std::optional<Point> shown = sprite == 0 ? std::nullopt : point_of(sprite_layout::clip.get(sprite));
        if (shown) {
            place(sprite_layout::layer.get(sprite), {.x = shown->x, .y = shown->y + *y - g_slide->clip.y});
        }
    }
    set_clip_position.get()(g_slide->clip_handle, g_slide->clip.x, *y);
}

}

namespace matching {

constexpr CodeSite panel_opens{0x4103F1, {0x48, 0x8B, 0x01, 0x48, 0x3B}};
constexpr CodeSite panel_closes{0x4101DA, {0x48, 0x8B, 0x01, 0x48, 0x3B}};
constexpr int pixels_per_frame = 25;
constexpr int hidden_y = -500;
constexpr int shown_y = -120;

struct Slide {
    std::uint32_t layer = 0;
    int y = 0;
    int target = 0;
};

std::optional<Slide> g_slide;

void on_panel_opens(safetyhook::Context& ctx)
{
    g_slide = {.layer = sprite_layout::layer.get(ctx.rcx), .y = static_cast<int>(ctx.r8), .target = shown_y};
}

void on_panel_closes(safetyhook::Context& ctx)
{
    g_slide = {.layer = sprite_layout::layer.get(ctx.rcx), .y = static_cast<int>(ctx.r8), .target = hidden_y};
}

void show_halfway()
{
    if (!g_slide) {
        return;
    }
    const std::optional<int> y = menu_poses::sliding_panel_halfway({.y = g_slide->y,
        .target = g_slide->target,
        .per_frame = pixels_per_frame,
        .lowest = hidden_y,
        .highest = shown_y});
    if (y) {
        place(g_slide->layer, {.x = 0, .y = *y});
    }
}

}

constexpr std::array hooks{
    CodeHook{song_information::clip_placed, song_information::on_clip_placed},
    CodeHook{matching::panel_opens, matching::on_panel_opens},
    CodeHook{matching::panel_closes, matching::on_panel_closes},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

void start_frame()
{
    song_information::g_slide.reset();
    matching::g_slide.reset();
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    if (song_information::g_slide && song_information::g_slide->panel - block < size) {
        song_information::g_slide.reset();
    }
}

void show_half_a_frame_ahead()
{
    song_information::show_halfway();
    matching::show_halfway();
}

}
