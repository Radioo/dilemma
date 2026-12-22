#include "games/vivid_wave/song_monitor.h"

#include "core/memory.h"
#include "core/menu_poses.h"
#include "core/temporarily.h"
#include "games/vivid_wave/sprite_layout.h"
#include "games/vivid_wave/sprite_points.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstddef>
#include <cstdint>
#include <optional>

namespace dilemma::vivid_wave::song_monitor {

namespace {

constexpr CodeSite place_monitor{0x455860, {0x48, 0x89, 0x5C, 0x24, 0x10}};
constexpr Field<std::int32_t> frames_until_loop_end{0x30};

bool g_recording = false;
std::uintptr_t g_monitor = 0;
safetyhook::MidHook g_place_monitor_hook;

namespace message {

constexpr CodeSite placed_on_clip{0x44FF43, {0x48, 0x8B, 0x01, 0xFF, 0x50}};
constexpr game::Function<void (*)(std::int32_t* x, std::int32_t* y, std::uintptr_t clip_handle)> centre_of{0xA43C0};

struct Placement {
    std::uint32_t layer = 0;
    std::uintptr_t clip_handle = 0;
    std::uint32_t clip = 0;
};

std::optional<Placement> g_placement;
safetyhook::MidHook g_placed_hook;

void on_placed(safetyhook::Context& ctx)
{
    g_placement = {.layer = sprite_layout::layer.get(ctx.rcx),
        .clip_handle = ctx.rdi,
        .clip = sprite_layout::clip_of_handle.get(ctx.rdi)};
}

void show_halfway()
{
    if (!g_placement || sprite_layout::clip_of_handle.get(g_placement->clip_handle) != g_placement->clip) {
        return;
    }
    menu_poses::Point halfway{};
    centre_of.get()(&halfway.x, &halfway.y, g_placement->clip_handle);
    sprite_points::place(g_placement->layer, halfway);
}

}

void on_place_monitor(safetyhook::Context& ctx)
{
    if (g_recording) {
        g_monitor = ctx.rcx;
    }
}

}

bool install()
{
    if (!game::matches(place_monitor) || !game::matches(message::placed_on_clip)) {
        return false;
    }
    g_place_monitor_hook = game::mid_hook_at(place_monitor, on_place_monitor);
    message::g_placed_hook = game::mid_hook_at(message::placed_on_clip, message::on_placed);
    return static_cast<bool>(g_place_monitor_hook) && static_cast<bool>(message::g_placed_hook);
}

void start_frame()
{
    g_monitor = 0;
    message::g_placement.reset();
    g_recording = true;
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    if (g_monitor >= block && g_monitor - block < size) {
        g_monitor = 0;
    }
    if (message::g_placement && message::g_placement->clip_handle - block < size) {
        message::g_placement.reset();
    }
}

void show_half_a_frame_ahead()
{
    g_recording = false;
    if (g_monitor != 0) {
        const Temporarily waits{frames_until_loop_end, g_monitor, 0};
        game::Function<std::int64_t (*)(std::uintptr_t)>{place_monitor.rva}.get()(g_monitor);
    }
    message::show_halfway();
}

}
