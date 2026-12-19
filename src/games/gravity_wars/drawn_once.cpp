#include "games/gravity_wars/drawn_once.h"

#include "core/memory.h"
#include "core/used_draws.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>

namespace dilemma::gravity_wars::drawn_once {

namespace {

constexpr CodeSite quad_drawn{0x1E6564, {0x25, 0xFF, 0xFF, 0xFF, 0xBF}};
constexpr CodeSite batch_drawn{0x115CC3, {0xC7, 0x47, 0x60, 0x00, 0x00}};
constexpr CodeSite long_notes_drawn{0x1163F0, {0xE9, 0x2B, 0xFD, 0xFF, 0xFF}};
constexpr CodeSite short_notes_drawn{0x11EDC7, {0xC7, 0x87, 0xB0, 0x01, 0x00}};
constexpr Field<std::uint32_t> quad_flags{0x90};
constexpr std::uint32_t quad_shown = 0x40000000;
constexpr Field<std::uint32_t> batch_count{0x60};
constexpr Field<std::uint32_t> short_notes_count{0x1B0};

bool g_recording = false;
UsedDraws g_quads;
UsedDraws g_lane;

void lane_drawn(const Field<std::uint32_t>& count, std::uintptr_t batch)
{
    if (g_recording) {
        g_lane.drawn({.address = count.at(batch), .queued = count.get(batch)});
    }
}

void on_quad_drawn(safetyhook::Context& ctx)
{
    if (g_recording && (ctx.eax & quad_shown) != 0) {
        g_quads.drawn({.address = quad_flags.at(ctx.edi), .queued = ctx.eax, .used = ctx.eax & ~quad_shown});
    }
}

void on_batch_drawn(safetyhook::Context& ctx)
{
    lane_drawn(batch_count, ctx.edi);
}

void on_long_notes_drawn(safetyhook::Context& ctx)
{
    lane_drawn(batch_count, ctx.eax);
}

void on_short_notes_drawn(safetyhook::Context& ctx)
{
    lane_drawn(short_notes_count, ctx.edi);
}

struct Hook {
    CodeSite site;
    safetyhook::MidHookFn callback;
};

constexpr std::array hooks{
    Hook{quad_drawn, on_quad_drawn},
    Hook{batch_drawn, on_batch_drawn},
    Hook{long_notes_drawn, on_long_notes_drawn},
    Hook{short_notes_drawn, on_short_notes_drawn},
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

void start_frame()
{
    g_quads.start_frame();
    g_lane.start_frame();
    g_recording = true;
}

void give_lane_back()
{
    g_lane.give_back();
}

void give_quads_back()
{
    g_recording = false;
    g_quads.give_back();
}

void show_frame_again()
{
    g_quads.take_back();
    g_lane.take_back();
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    g_quads.forget_freed(block, size);
    g_lane.forget_freed(block, size);
}

}
