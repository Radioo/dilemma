#include "games/gravity_wars/menu_replay_holds.h"

#include "core/memory.h"
#include "games/gravity_wars/draw_queues.h"
#include "games/gravity_wars/menu_motion.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace dilemma::gravity_wars::menu_replay_holds {

namespace {

struct Hold {
    CodeSite start;
    std::uintptr_t after;
};

constexpr std::array holds{
    Hold{{0x1B0AC0, {0x53, 0x8B, 0x5C, 0x24, 0x10}}, 0x1B0BF4},
    Hold{{0x12CCC6, {0xE8, 0x95, 0x50, 0xF1, 0xFF}}, 0x12CCCB},
    Hold{{0x43150, {0x53, 0x8B, 0x5C, 0x24, 0x08}}, 0x4317C},
    Hold{{0x6E20, {0x83, 0xEC, 0x10, 0x53, 0x55}}, 0x6E8F},
    Hold{{0x5A2E4, {0xFF, 0x87, 0x9C, 0x00, 0x00}}, 0x5A2EA},
};

constexpr CodeBytes machine_run_bytes{0x8B, 0x46, 0x10, 0x33, 0xD2};
constexpr std::uintptr_t machine_run_return = 0x49;
constexpr std::array<std::uintptr_t, 74> machine_runs{
    0xF9F0,
    0x3BF70,
    0x3C710,
    0x3CC70,
    0x3D1B0,
    0x3D880,
    0x3DEC0,
    0x3E440,
    0x3EE10,
    0x40750,
    0x41000,
    0x41480,
    0x41980,
    0x43F40,
    0x447F0,
    0x45E90,
    0x472C0,
    0x47FF0,
    0x49340,
    0x4A810,
    0x4AD80,
    0x4B5A0,
    0x4E3A0,
    0x4F110,
    0x50250,
    0x52F60,
    0x581F0,
    0x599D0,
    0x60940,
    0x61450,
    0x66B70,
    0x66C10,
    0x68E40,
    0x6AF50,
    0x6BA80,
    0x6CF70,
    0x6D4B0,
    0x70360,
    0x713C0,
    0x763D0,
    0x76E20,
    0x777F0,
    0x77D60,
    0x79810,
    0x8D4D0,
    0x907E0,
    0x91230,
    0x93330,
    0x933D0,
    0x94BA0,
    0x97110,
    0x9AEC0,
    0x9F340,
    0xA18F0,
    0xA2700,
    0xA3E50,
    0xA5410,
    0xA6C60,
    0xA87A0,
    0xABBB0,
    0xB0330,
    0xE2D30,
    0xE2E20,
    0xE2F60,
    0xE3000,
    0xFC180,
    0x12A4C0,
    0x12C4C0,
    0x133B50,
    0x133BF0,
    0x140890,
    0x162960,
    0x1669F0,
    0x169560,
};

constexpr CodeSite store_panel_range{0x56945, {0x8B, 0x83, 0x08, 0xF5, 0x08}};
constexpr Field<std::int32_t> stack_last_panel{0x3C};
constexpr Field<std::int32_t> stack_first_panel{0x48};
constexpr CodeSite sort_name_added{0xA5E4F, {0xE8, 0x3C, 0x20, 0x10, 0x00}};

struct PanelRange {
    std::int32_t first = 0;
    std::int32_t last = 0;
};

PanelRange g_panels;
std::uint32_t g_sort_name_vertex = 0;
std::array<safetyhook::MidHook, holds.size()> g_hold_hooks;
std::array<safetyhook::MidHook, machine_runs.size()> g_machine_hooks;
safetyhook::MidHook g_store_panel_range_hook;
safetyhook::MidHook g_sort_name_added_hook;

constexpr CodeSite machine_run(std::size_t index)
{
    return {machine_runs[index], machine_run_bytes};
}

void hold_until(safetyhook::Context& ctx, std::uintptr_t after)
{
    if (menu_motion::replaying()) {
        ctx.eax = 0;
        ctx.eip = game::address(after);
    }
}

template <std::size_t Index> void on_hold(safetyhook::Context& ctx)
{
    hold_until(ctx, holds[Index].after);
}

template <std::size_t Index> void on_machine_run(safetyhook::Context& ctx)
{
    hold_until(ctx, machine_runs[Index] + machine_run_return);
}

void on_store_panel_range(safetyhook::Context& ctx)
{
    if (!menu_motion::replaying()) {
        g_panels = {.first = stack_first_panel.get(ctx.esp), .last = stack_last_panel.get(ctx.esp)};
        return;
    }
    stack_first_panel.set(ctx.esp, g_panels.first);
    stack_last_panel.set(ctx.esp, g_panels.last);
    ctx.edi = static_cast<std::uintptr_t>(g_panels.first);
}

void on_sort_name_added(safetyhook::Context& ctx)
{
    const auto font = read<std::uintptr_t>(ctx.eax);
    if (font == 0) {
        return;
    }
    if (menu_motion::replaying()) {
        draw_queues::remove_text(font, g_sort_name_vertex);
    } else {
        g_sort_name_vertex = draw_queues::text_vertices(font);
    }
}

template <std::size_t... Index> bool hook_holds(std::index_sequence<Index...>)
{
    ((g_hold_hooks[Index] = game::mid_hook_at(holds[Index].start, on_hold<Index>)), ...);
    return (static_cast<bool>(g_hold_hooks[Index]) && ...);
}

template <std::size_t... Index> bool hook_machines(std::index_sequence<Index...>)
{
    ((g_machine_hooks[Index] = game::mid_hook_at(machine_run(Index), on_machine_run<Index>)), ...);
    return (static_cast<bool>(g_machine_hooks[Index]) && ...);
}

bool sites_match()
{
    return std::ranges::all_of(holds, [](const Hold& hold) { return game::matches(hold.start); })
        && std::ranges::all_of(
            machine_runs, [](std::uintptr_t run) { return game::matches(CodeSite{run, machine_run_bytes}); })
        && game::matches(store_panel_range) && game::matches(sort_name_added);
}

}

bool install()
{
    if (!sites_match()) {
        return false;
    }
    g_store_panel_range_hook = game::mid_hook_at(store_panel_range, on_store_panel_range);
    g_sort_name_added_hook = game::mid_hook_at(sort_name_added, on_sort_name_added);
    return hook_holds(std::make_index_sequence<holds.size()>{})
        && hook_machines(std::make_index_sequence<machine_runs.size()>{});
}

}
