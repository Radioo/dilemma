#include "games/vivid_wave/early_presses.h"

#include "games/vivid_wave/code_hooks.h"
#include "games/vivid_wave/song_layout.h"

#include <safetyhook.hpp>

#include <array>
#include <cstdint>

namespace dilemma::vivid_wave::early_presses {

namespace {

constexpr CodeSite button_lane{0x5217D0, {0xC7, 0x44, 0x24, 0x30, 0xFF}};
constexpr CodeSite button_lanes_done{0x521835, {0x48, 0x8B, 0x83, 0x90, 0x4B}};
constexpr CodeSite fx_pick_tick{0x5218E5, {0x41, 0x2B, 0xC7, 0x83, 0xF8}};
constexpr CodeSite fx_hold_tick{0x52085B, {0x8B, 0x53, 0x24, 0x2B, 0xF1}};
constexpr CodeSite fx_judge_tick{0x5205C0, {0x41, 0x2B, 0xD8, 0x47, 0x8B}};
constexpr std::uint32_t fx_left = 0x10;
constexpr std::uint32_t fx_right = 0x20;
constexpr std::uintptr_t fx_right_kind = 2;

std::uint32_t g_pressed = 0;
std::int32_t g_tick = 0;

std::uint32_t ticks_ahead(std::uint32_t button)
{
    return (g_pressed & button) != 0 ? 1U : 0U;
}

std::uint32_t fx_ticks_ahead(std::uintptr_t kind)
{
    return ticks_ahead(kind == fx_right_kind ? fx_right : fx_left);
}

void on_button_lane(safetyhook::Context& ctx)
{
    if (g_pressed == 0) {
        return;
    }
    if (ctx.rsi == 0) {
        g_tick = song_layout::notes::tick.get(ctx.rbx);
    }
    song_layout::notes::tick.set(ctx.rbx, g_tick + static_cast<std::int32_t>(ticks_ahead(1U << ctx.rsi)));
}

void on_button_lanes_done(safetyhook::Context& ctx)
{
    if (g_pressed != 0) {
        song_layout::notes::tick.set(ctx.rbx, g_tick);
    }
}

void on_fx_pick_tick(safetyhook::Context& ctx)
{
    ctx.rax += fx_ticks_ahead(ctx.rsi);
}

void on_fx_hold_tick(safetyhook::Context& ctx)
{
    ctx.rsi += fx_ticks_ahead(ctx.r10);
}

void on_fx_judge_tick(safetyhook::Context& ctx)
{
    const std::uint32_t ahead = fx_ticks_ahead(ctx.r15);
    ctx.rax += ahead;
    ctx.rbx += ahead;
}

constexpr std::array hooks{
    CodeHook{button_lane, on_button_lane},
    CodeHook{button_lanes_done, on_button_lanes_done},
    CodeHook{fx_pick_tick, on_fx_pick_tick},
    CodeHook{fx_hold_tick, on_fx_hold_tick},
    CodeHook{fx_judge_tick, on_fx_judge_tick},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

void judge_as_next_tick(std::uint32_t pressed)
{
    g_pressed = pressed;
}

void judge_as_this_tick()
{
    g_pressed = 0;
}

}
