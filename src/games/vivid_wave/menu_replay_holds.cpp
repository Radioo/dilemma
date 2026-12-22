#include "games/vivid_wave/menu_replay_holds.h"

#include "core/memory.h"
#include "games/vivid_wave/menu_motion.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstdint>

namespace dilemma::vivid_wave::menu_replay_holds {

namespace {

constexpr std::uintptr_t return_at_once = 0x42C0;
constexpr CodeSite play_sound{0x637830, {0x48, 0x89, 0x5C, 0x24, 0x08}};
constexpr CodeBytes machine_run_bytes{0x40, 0x53, 0x48, 0x83, 0xEC};
constexpr std::array<std::uintptr_t, 99> machine_runs{
    0x2E350,
    0x33E00,
    0x33FA0,
    0x340C0,
    0x34200,
    0x34330,
    0x34460,
    0x34590,
    0x346C0,
    0x35AE0,
    0x36EE0,
    0x37020,
    0x37150,
    0x37280,
    0x37650,
    0x377A0,
    0x38F20,
    0x39170,
    0x39BC0,
    0x3A570,
    0x3AC00,
    0x3ADB0,
    0x3C260,
    0x3DD30,
    0x40220,
    0x40CA0,
    0x40FD0,
    0x41220,
    0x416C0,
    0x41A30,
    0x428D0,
    0x54AC0,
    0x55610,
    0x6BD00,
    0x78A00,
    0x7C720,
    0x80D40,
    0x82380,
    0x84120,
    0x87480,
    0x8C460,
    0x93BB0,
    0x9F5C0,
    0x9FA70,
    0x9FD60,
    0xA05F0,
    0xA0BC0,
    0xA0CF0,
    0xA1400,
    0xA1B80,
    0xA2780,
    0xC6C10,
    0xC6E00,
    0xC7280,
    0xC7940,
    0xC83F0,
    0xC8530,
    0xC8760,
    0xC8960,
    0xC9DB0,
    0xC9F40,
    0xCCAF0,
    0xCD560,
    0xCDF20,
    0xCDFE0,
    0xCE150,
    0xCE6B0,
    0xCEE40,
    0xCF290,
    0xCF620,
    0xCFB60,
    0xD0320,
    0xD0490,
    0xD05D0,
    0xD1530,
    0xD2630,
    0xD2960,
    0xD2E00,
    0xD33E0,
    0x112810,
    0x1129C0,
    0x113440,
    0x11F2A0,
    0x121940,
    0x1325C0,
    0x132A20,
    0x15C770,
    0x15CD50,
    0x15D460,
    0x15D5A0,
    0x15EF60,
    0x15F020,
    0x1615E0,
    0x191FB0,
    0x1B4BE0,
    0x1D9C10,
    0x1DDB20,
    0x1DEDE0,
    0x1EFB20,
};

safetyhook::MidHook g_sound_hook;
std::array<safetyhook::MidHook, machine_runs.size()> g_machine_hooks;

CodeSite machine_run(std::uintptr_t run)
{
    return {run, machine_run_bytes};
}

void on_held_function(safetyhook::Context& ctx)
{
    if (menu_motion::replaying()) {
        ctx.rax = 0;
        ctx.rip = game::address(return_at_once);
    }
}

bool sites_match()
{
    return game::matches(play_sound)
        && std::ranges::all_of(machine_runs, [](std::uintptr_t run) { return game::matches(machine_run(run)); });
}

}

bool install()
{
    if (!sites_match()) {
        return false;
    }
    g_sound_hook = game::mid_hook_at(play_sound, on_held_function);
    std::ranges::transform(machine_runs, g_machine_hooks.begin(),
        [](std::uintptr_t run) { return game::mid_hook_at(machine_run(run), on_held_function); });
    return g_sound_hook && std::ranges::all_of(g_machine_hooks, [](const safetyhook::MidHook& hook) {
        return static_cast<bool>(hook);
    });
}

}
