#include "features/knob_input.h"

#include "core/knob_filter.h"
#include "core/menu_ticks.h"
#include "features/input_hold.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <array>
#include <chrono>
#include <cstdint>

namespace dilemma::knob_input {

namespace {

namespace kfca_device {
constexpr int knobs = 4;
constexpr Field<std::uint16_t> knobs_now{0x0A};
constexpr Field<std::uint16_t> knobs_before{0x12};
}

namespace cPadTickVol {
constexpr Field<std::uint8_t> enabled{0x04};
constexpr Field<std::int32_t> knob{0x08};
constexpr Field<std::int32_t> ticks{0x1C};
}

constexpr int menu_knobs = 2;
constexpr int counts_per30_degrees = 85;
constexpr int counts_per45_degrees = 128;

constexpr int sixteen_bit_shift = 6;
constexpr int counts_per_quarter = 4;

struct Knob {
    KnobFilter filter;
    int delta = 0;
    int quarter = 0;
    int quarter_remainder = 0;
};

struct MenuKnob {
    MenuTickFilter filter;
    MenuTickCounter degrees_30{counts_per30_degrees};
    MenuTickCounter degrees_45{counts_per45_degrees};
    int ticks_30 = 0;
    int ticks_45 = 0;
};

using KfcaPoll = void(__thiscall*)(std::uintptr_t device);

KfcaPoll g_poll = nullptr;
FramesPerUpdate g_frames_per_update = nullptr;
safetyhook::InlineHook g_knob_delta_hook;
safetyhook::InlineHook g_knob_delta_quarter_hook;
std::array<Knob, kfca_device::knobs> g_knobs;
std::array<MenuKnob, menu_knobs> g_menu_knobs;
int g_held_updates = 0;

std::int64_t steady_now_ms()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

void hold_knobs()
{
    for (Knob& knob : g_knobs) {
        knob.delta = 0;
        knob.quarter = 0;
    }
    for (MenuKnob& menu : g_menu_knobs) {
        menu.ticks_30 = 0;
        menu.ticks_45 = 0;
    }
}

void __fastcall hooked_kfca_poll(std::uintptr_t device, void*)
{
    g_poll(device);
    game_log::on_game_thread();
    if (input_hold::held()) {
        hold_knobs();
        ++g_held_updates;
        return;
    }
    const std::int64_t now_ms = steady_now_ms();
    const int frames_per_update = g_frames_per_update() * (1 + g_held_updates);
    g_held_updates = 0;
    for (int index = 0; index < kfca_device::knobs; ++index) {
        const int now = read<std::uint16_t>(kfca_device::knobs_now.at(device) + 2 * index);
        const int before = read<std::uint16_t>(kfca_device::knobs_before.at(device) + 2 * index);
        const auto turn = static_cast<std::int16_t>((now - before) << sixteen_bit_shift);
        Knob& knob = g_knobs[index];
        knob.delta = knob.filter.update(now_ms, turn, frames_per_update) / (1 << sixteen_bit_shift);
        knob.quarter_remainder += knob.delta;
        knob.quarter = knob.quarter_remainder / counts_per_quarter;
        knob.quarter_remainder -= knob.quarter * counts_per_quarter;
        if (index < menu_knobs) {
            MenuKnob& menu = g_menu_knobs[index];
            const int motion = menu.filter.update(now_ms, now);
            menu.ticks_30 = menu.degrees_30.update(motion, frames_per_update);
            menu.ticks_45 = menu.degrees_45.update(motion, frames_per_update);
        }
    }
}

void __fastcall hooked_tick_vol_update(std::uintptr_t pad, void*)
{
    const int knob = cPadTickVol::knob.get(pad) == 1 ? 1 : 0;
    const bool enabled = cPadTickVol::enabled.get(pad) != 0;
    cPadTickVol::ticks.set(pad, enabled ? menu_ticks(knob, TickSize::degrees30) : 0);
}

const Knob& knob_at(int index)
{
    return g_knobs[index < kfca_device::knobs ? index : kfca_device::knobs - 1];
}

int __cdecl knob_delta(std::uintptr_t, int index)
{
    return knob_at(index).delta;
}

int __cdecl knob_delta_quarter(std::uintptr_t, int index)
{
    return knob_at(index).quarter;
}

__declspec(naked) void knob_delta_thunk()
{
    __asm {
        push eax
        push ecx
        call knob_delta
        add esp, 8
        ret
    }
}

__declspec(naked) void knob_delta_quarter_thunk()
{
    __asm {
        push eax
        push ecx
        call knob_delta_quarter
        add esp, 8
        ret
    }
}

}

int menu_ticks(int knob, TickSize size)
{
    const MenuKnob& menu = g_menu_knobs[knob == 1 ? 1 : 0];
    return size == TickSize::degrees45 ? menu.ticks_45 : menu.ticks_30;
}

bool install(const Sites& sites, FramesPerUpdate frames_per_update)
{
    if (!game::matches(sites.kfca_poll_slot) || !game::matches(sites.knob_delta)
        || !game::matches(sites.knob_delta_quarter) || !game::matches(sites.tick_vol_update_slot)) {
        return false;
    }
    g_frames_per_update = frames_per_update;
    g_knob_delta_hook = game::inline_hook_at(sites.knob_delta, &knob_delta_thunk);
    g_knob_delta_quarter_hook = game::inline_hook_at(sites.knob_delta_quarter, &knob_delta_quarter_thunk);
    g_poll = function_at<KfcaPoll>(game::address(sites.kfca_poll_slot.target_rva));
    return game::replace_pointer(sites.tick_vol_update_slot, &hooked_tick_vol_update)
        && game::replace_pointer(sites.kfca_poll_slot, &hooked_kfca_poll);
}

}
