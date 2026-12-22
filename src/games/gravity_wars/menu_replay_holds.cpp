#include "games/gravity_wars/menu_replay_holds.h"

#include "core/memory.h"
#include "games/gravity_wars/draw_queues.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/edition_hooks.h"
#include "games/gravity_wars/menu_motion.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <span>
#include <utility>

namespace dilemma::gravity_wars::menu_replay_holds {

namespace {

struct Hold {
    CodeSite start;
    std::uintptr_t after;
};

constexpr std::size_t most_holds = 4;
constexpr std::array<Hold, most_holds> gravity_wars_holds{{
    {{0x1B0AC0, {0x53, 0x8B, 0x5C, 0x24, 0x10}}, 0x1B0BF4},
    {{0x43150, {0x53, 0x8B, 0x5C, 0x24, 0x08}}, 0x4317C},
    {{0x6E20, {0x83, 0xEC, 0x10, 0x53, 0x55}}, 0x6E8F},
    {{0x5A2E4, {0xFF, 0x87, 0x9C, 0x00, 0x00}}, 0x5A2EA},
}};
constexpr std::array heavenly_haven_holds{
    Hold{{0x1F3E60, {0x53, 0x8B, 0x5C, 0x24, 0x10}}, 0x1F3F94},
    Hold{{0x48140, {0x53, 0x8B, 0x5C, 0x24, 0x08}}, 0x4816C},
    Hold{{0x77F0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}}, 0x7867},
};
constexpr PerEdition<std::span<const Hold>> holds{
    .gravity_wars{gravity_wars_holds}, .heavenly_haven{heavenly_haven_holds}};

constexpr CodeBytes machine_run_bytes{0x8B, 0x46, 0x10, 0x33, 0xD2};
constexpr std::uintptr_t machine_run_return = 0x49;
constexpr std::array<std::uintptr_t, 74> gravity_wars_machine_runs{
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
constexpr std::size_t most_machine_runs = 84;
constexpr std::array<std::uintptr_t, most_machine_runs> heavenly_haven_machine_runs{
    0x10460,
    0x3EF60,
    0x3F7A0,
    0x3FD00,
    0x40240,
    0x40910,
    0x40F50,
    0x41570,
    0x42070,
    0x45030,
    0x45FA0,
    0x46420,
    0x46920,
    0x48B40,
    0x49160,
    0x49A40,
    0x4B120,
    0x4D140,
    0x4E270,
    0x4F6E0,
    0x50B50,
    0x510C0,
    0x518E0,
    0x54730,
    0x572E0,
    0x5B6F0,
    0x5C200,
    0x61DB0,
    0x61E50,
    0x630F0,
    0x65F80,
    0x680D0,
    0x68C00,
    0x69010,
    0x6A570,
    0x6AC30,
    0x6DF30,
    0x6ED80,
    0x6FEA0,
    0x774D0,
    0x79250,
    0x79CD0,
    0x7A700,
    0x7AD20,
    0x7C770,
    0x8F290,
    0x927C0,
    0x93220,
    0x96750,
    0x967F0,
    0x98050,
    0x9A7D0,
    0xA1980,
    0xA7E90,
    0xAAA90,
    0xAC530,
    0xB07E0,
    0xB1DF0,
    0xB3C50,
    0xB5A60,
    0xB69E0,
    0xB9340,
    0xBA430,
    0xBC090,
    0xC0C50,
    0xF1780,
    0xFDAF0,
    0xFDC20,
    0x107C10,
    0x13DB20,
    0x13FA20,
    0x142230,
    0x1422D0,
    0x14E890,
    0x160C50,
    0x188760,
    0x18C830,
    0x18F3A0,
    0x220090,
    0x222470,
    0x230480,
    0x232590,
    0x232C00,
    0x2352A0,
};
constexpr PerEdition<std::span<const std::uintptr_t>> machine_runs{
    .gravity_wars{gravity_wars_machine_runs}, .heavenly_haven{heavenly_haven_machine_runs}};

constexpr PerEdition<CodeSite> store_panel_range{
    .gravity_wars{0x56945, {0x8B, 0x83, 0x08, 0xF5, 0x08}},
    .heavenly_haven{not_in_this_edition},
};
constexpr Field<std::int32_t> stack_last_panel{0x3C};
constexpr Field<std::int32_t> stack_first_panel{0x48};
constexpr PerEdition<CodeSite> sort_name_added{
    .gravity_wars{0xA5E4F, {0xE8, 0x3C, 0x20, 0x10, 0x00}},
    .heavenly_haven{0xB12B5, {0xE8, 0x46, 0x90, 0x13, 0x00}},
};

struct PanelRange {
    std::int32_t first = 0;
    std::int32_t last = 0;
};

PanelRange g_panels;
std::uint32_t g_sort_name_vertex = 0;
std::array<safetyhook::MidHook, most_holds> g_hold_hooks;
std::array<safetyhook::MidHook, most_machine_runs> g_machine_hooks;

CodeSite machine_run(std::uintptr_t run)
{
    return {run, machine_run_bytes};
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
    hold_until(ctx, (*holds)[Index].after);
}

template <std::size_t Index> void on_machine_run(safetyhook::Context& ctx)
{
    hold_until(ctx, (*machine_runs)[Index] + machine_run_return);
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

constexpr std::array text_and_panel_hooks{
    EditionHook{store_panel_range, on_store_panel_range},
    EditionHook{sort_name_added, on_sort_name_added},
};

std::array<safetyhook::MidHook, text_and_panel_hooks.size()> g_text_and_panel_hooks;

template <std::size_t... Index>
constexpr std::array<safetyhook::MidHookFn, sizeof...(Index)> hold_callbacks(std::index_sequence<Index...>)
{
    return {on_hold<Index>...};
}

template <std::size_t... Index>
constexpr std::array<safetyhook::MidHookFn, sizeof...(Index)> machine_run_callbacks(std::index_sequence<Index...>)
{
    return {on_machine_run<Index>...};
}

bool hook_holds()
{
    constexpr auto callbacks = hold_callbacks(std::make_index_sequence<most_holds>{});
    for (std::size_t i = 0; i < holds->size(); ++i) {
        g_hold_hooks[i] = game::mid_hook_at((*holds)[i].start, callbacks[i]);
    }
    return std::ranges::all_of(std::span{g_hold_hooks}.first(holds->size()),
        [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); });
}

bool hook_machines()
{
    constexpr auto callbacks = machine_run_callbacks(std::make_index_sequence<most_machine_runs>{});
    for (std::size_t i = 0; i < machine_runs->size(); ++i) {
        g_machine_hooks[i] = game::mid_hook_at(machine_run((*machine_runs)[i]), callbacks[i]);
    }
    return std::ranges::all_of(std::span{g_machine_hooks}.first(machine_runs->size()),
        [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); });
}

bool sites_match()
{
    return std::ranges::all_of(*holds, [](const Hold& hold) { return game::matches(hold.start); })
        && std::ranges::all_of(*machine_runs, [](std::uintptr_t run) { return game::matches(machine_run(run)); });
}

}

bool install()
{
    return sites_match() && edition_hooks::install(text_and_panel_hooks, g_text_and_panel_hooks) && hook_holds()
        && hook_machines();
}

}
