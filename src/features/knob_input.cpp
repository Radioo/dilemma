#include "features/knob_input.h"

#include "core/knob_filter.h"
#include "core/menu_ticks.h"
#include "features/knob_queries.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <array>
#include <chrono>
#include <cstdint>

namespace dilemma::knob_input {

namespace {

constexpr int knobs = 4;

namespace cPadTickVol {
constexpr std::uintptr_t base_size = 2 * sizeof(std::uintptr_t);
constexpr Field<std::uint8_t> enabled{sizeof(std::uintptr_t)};
constexpr Field<std::int32_t> knob{base_size};
constexpr Field<std::int32_t> counts_per_tick{base_size + 0x04};
constexpr Field<std::int32_t> ticks{base_size + 0x14};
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

using DevicePoll = void(__thiscall*)(std::uintptr_t device);

DevicePoll g_poll = nullptr;
FramesPerUpdate g_frames_per_update = nullptr;
ReadingsHeld g_readings_held = nullptr;
Field<std::uint16_t> g_knobs_now{};
Field<std::uint16_t> g_knobs_before{};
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

void __fastcall hooked_poll(std::uintptr_t device, void*)
{
    g_poll(device);
    game_log::on_game_thread();
    if (g_readings_held()) {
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

}

int delta(int knob)
{
    return knob_at(knob).delta;
}

int delta_quarter(int knob)
{
    return knob_at(knob).quarter;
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

bool never_held()
{
    return false;
}

bool install(const Sites& sites, FramesPerUpdate frames_per_update, ReadingsHeld readings_held)
{
    const knob_queries::Sites queries{.delta = sites.knob_delta, .delta_quarter = sites.knob_delta_quarter};
    if (!game::matches(sites.poll_slot) || !knob_queries::matches(queries)
        || !game::matches(sites.tick_vol_update_slot)) {
        return false;
    }
    g_frames_per_update = frames_per_update;
    g_readings_held = readings_held;
    g_knobs_now = sites.knobs_now;
    g_knobs_before = sites.knobs_before;
    g_poll = function_at<DevicePoll>(game::address(sites.poll_slot.target_rva));
    return knob_queries::install(queries) && game::replace_pointer(sites.tick_vol_update_slot, &hooked_tick_vol_update)
        && game::replace_pointer(sites.poll_slot, &hooked_poll);
}

}
