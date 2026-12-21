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

constexpr int knobs = 4;

namespace cPadTickVol {
constexpr Field<std::uint8_t> enabled{0x04};
constexpr Field<std::int32_t> knob{0x08};
constexpr Field<std::int32_t> counts_per_tick{0x0C};
constexpr Field<std::int32_t> ticks{0x1C};
}

constexpr int menu_knobs = 2;
constexpr int tick_sizes = 3;
constexpr int frames_per_poll_ahead = 1;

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
    std::array<MenuTickCounter, tick_sizes> counters{MenuTickCounter{counts_per_tick(TickSize::degrees30)},
        MenuTickCounter{counts_per_tick(TickSize::degrees45)}, MenuTickCounter{counts_per_tick(TickSize::degrees60)}};
    std::array<int, tick_sizes> ticks{};
};

struct State {
    std::array<Knob, knobs> knobs;
    std::array<MenuKnob, menu_knobs> menu_knobs;
    int held_updates = 0;
};

using KfcaPoll = void(__thiscall*)(std::uintptr_t device);

KfcaPoll g_poll = nullptr;
FramesPerUpdate g_frames_per_update = nullptr;
Field<std::uint16_t> g_knobs_now{};
Field<std::uint16_t> g_knobs_before{};
safetyhook::InlineHook g_knob_delta_hook;
safetyhook::InlineHook g_knob_delta_quarter_hook;
State g_state;
State g_before_poll_ahead;
bool g_polling_ahead = false;

std::int64_t steady_now_ms()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch())
        .count();
}

std::size_t size_index(TickSize size)
{
    return static_cast<std::size_t>(size);
}

void hold_knobs()
{
    for (Knob& knob : g_state.knobs) {
        knob.delta = 0;
        knob.quarter = 0;
    }
    for (MenuKnob& menu : g_state.menu_knobs) {
        menu.ticks.fill(0);
    }
}

int frames_of_poll()
{
    if (g_polling_ahead) {
        return frames_per_poll_ahead;
    }
    const int frames = g_frames_per_update() * (1 + g_state.held_updates);
    g_state.held_updates = 0;
    return frames;
}

void count_menu_ticks(MenuKnob& menu, std::int64_t now_ms, int position, int frames_per_update)
{
    const int motion = menu.filter.update(now_ms, position);
    for (std::size_t size = 0; size < tick_sizes; ++size) {
        menu.ticks[size] = menu.counters[size].update(motion, frames_per_update);
    }
}

void __fastcall hooked_kfca_poll(std::uintptr_t device, void*)
{
    g_poll(device);
    game_log::on_game_thread();
    if (input_hold::held()) {
        hold_knobs();
        ++g_state.held_updates;
        return;
    }
    const std::int64_t now_ms = steady_now_ms();
    const int frames_per_update = frames_of_poll();
    for (int index = 0; index < knobs; ++index) {
        const int now = read<std::uint16_t>(g_knobs_now.at(device) + 2 * index);
        const int before = read<std::uint16_t>(g_knobs_before.at(device) + 2 * index);
        const auto turn = static_cast<std::int16_t>((now - before) << sixteen_bit_shift);
        Knob& knob = g_state.knobs[index];
        knob.delta = knob.filter.update(now_ms, turn, frames_per_update) / (1 << sixteen_bit_shift);
        knob.quarter_remainder += knob.delta;
        knob.quarter = knob.quarter_remainder / counts_per_quarter;
        knob.quarter_remainder -= knob.quarter * counts_per_quarter;
        if (index < menu_knobs) {
            count_menu_ticks(g_state.menu_knobs[index], now_ms, now, frames_per_update);
        }
    }
}

void __fastcall hooked_tick_vol_update(std::uintptr_t pad, void*)
{
    const int knob = cPadTickVol::knob.get(pad) == 1 ? 1 : 0;
    const bool enabled = cPadTickVol::enabled.get(pad) != 0;
    const TickSize size = tick_size_of(cPadTickVol::counts_per_tick.get(pad));
    cPadTickVol::ticks.set(pad, enabled ? menu_ticks(knob, size) : 0);
}

const Knob& knob_at(int index)
{
    return g_state.knobs[index < knobs ? index : knobs - 1];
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
    return g_state.menu_knobs[knob == 1 ? 1 : 0].ticks[size_index(size)];
}

void begin_poll_ahead()
{
    g_before_poll_ahead = g_state;
    g_polling_ahead = true;
}

void undo_poll_ahead()
{
    if (g_polling_ahead) {
        g_state = g_before_poll_ahead;
        g_polling_ahead = false;
    }
}

bool install(const Sites& sites, FramesPerUpdate frames_per_update)
{
    if (!game::matches(sites.kfca_poll_slot) || !game::matches(sites.knob_delta)
        || !game::matches(sites.knob_delta_quarter) || !game::matches(sites.tick_vol_update_slot)) {
        return false;
    }
    g_frames_per_update = frames_per_update;
    g_knobs_now = sites.knobs_now;
    g_knobs_before = sites.knobs_before;
    g_knob_delta_hook = game::inline_hook_at(sites.knob_delta, &knob_delta_thunk);
    g_knob_delta_quarter_hook = game::inline_hook_at(sites.knob_delta_quarter, &knob_delta_quarter_thunk);
    g_poll = function_at<KfcaPoll>(game::address(sites.kfca_poll_slot.target_rva));
    return game::replace_pointer(sites.tick_vol_update_slot, &hooked_tick_vol_update)
        && game::replace_pointer(sites.kfca_poll_slot, &hooked_kfca_poll);
}

}
