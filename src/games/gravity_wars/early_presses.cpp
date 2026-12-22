#include "games/gravity_wars/early_presses.h"

#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/song_layout.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::early_presses {

namespace {

constexpr std::size_t tick_reads = 5;
using Sites = std::array<CodeSite, tick_reads>;

constexpr PerEdition<Sites> sites{
    .gravity_wars{{
        {0x10E3A1, {0xC7, 0x44, 0x24, 0x30, 0xFF}},
        {0x10E45D, {0x83, 0xCB, 0xFF, 0x33, 0xFF}},
        {0x10E49E, {0x2B, 0xD6, 0x2B, 0x15, 0x74}},
        {0x10EEFC, {0x2B, 0xF1, 0x83, 0x7F, 0x24}},
        {0x10F157, {0x8B, 0x04, 0xB5, 0xA8, 0xA4}},
    }},
    .heavenly_haven{{
        {0x11ABF3, {0xC7, 0x44, 0x24, 0x10, 0xFF}},
        {0x11ACAD, {0x83, 0xCB, 0xFF, 0x33, 0xFF}},
        {0x11ACEE, {0x2B, 0xD6, 0x2B, 0x15, 0x1C}},
        {0x11B78C, {0x2B, 0xF1, 0x83, 0x7F, 0x24}},
        {0x11B9E7, {0x8B, 0x04, 0xB5, 0x0C, 0x58}},
    }},
};
constexpr std::uint32_t fx_left = 0x10;
constexpr std::uint32_t fx_right = 0x20;
constexpr std::uintptr_t fx_right_kind = 2;

std::uint32_t g_pressed = 0;
std::int32_t g_tick = 0;
std::array<safetyhook::MidHook, std::tuple_size_v<Sites>> g_hooks;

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
    if (ctx.edi == 0) {
        g_tick = song_layout::notes::tick->get(ctx.ebp);
    }
    song_layout::notes::tick->set(ctx.ebp, g_tick + static_cast<std::int32_t>(ticks_ahead(1U << ctx.edi)));
}

void on_button_lanes_done(safetyhook::Context& ctx)
{
    if (g_pressed != 0) {
        song_layout::notes::tick->set(ctx.ebp, g_tick);
    }
}

void on_fx_pick_tick(safetyhook::Context& ctx)
{
    ctx.edx += fx_ticks_ahead(ctx.ecx);
}

void on_fx_hold_tick(safetyhook::Context& ctx)
{
    ctx.esi += fx_ticks_ahead(ctx.eax);
}

void on_fx_judge_tick(safetyhook::Context& ctx)
{
    ctx.ecx += fx_ticks_ahead(ctx.esi);
}

}

bool install()
{
    if (!std::ranges::all_of(*sites, [](const CodeSite& site) { return game::matches(site); })) {
        return false;
    }
    constexpr std::array<safetyhook::MidHookFn, std::tuple_size_v<Sites>> callbacks{
        on_button_lane, on_button_lanes_done, on_fx_pick_tick, on_fx_hold_tick, on_fx_judge_tick};
    for (std::size_t i = 0; i < callbacks.size(); ++i) {
        g_hooks[i] = game::mid_hook_at((*sites)[i], callbacks[i]);
    }
    return std::ranges::all_of(g_hooks, [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); });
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
