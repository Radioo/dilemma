#include "games/booth/music_select_steps.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "features/step_holds.h"
#include "games/booth/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstdint>
#include <unordered_map>

namespace dilemma::booth::music_select_steps {

namespace {

constexpr CodeSite state_switch{0x46195, {0x8B, 0x85, 0x38, 0x05, 0x00}};
constexpr std::uintptr_t state_switch_end = 0x46B7D;
constexpr Field<std::int32_t> select_state{0x538};
constexpr CodeSite leave_countdown_check{0x4691B, {0x83, 0xBD, 0xC0, 0x05, 0x00}};
constexpr std::uintptr_t leave_countdown_running = 0x4694F;
constexpr Field<std::int32_t> countdown{0x5C0};
constexpr CodeSite step_forward_done_check{0x4624A, {0x83, 0xBD, 0xC0, 0x05, 0x00}};
constexpr CodeSite step_back_done_check{0x462C4, {0x83, 0xBD, 0xC0, 0x05, 0x00}};

constexpr std::array states_on_both_updates{2, 3, 5, 6, 13};

struct SeenState {
    std::int32_t state;
    std::uint64_t update;
};

safetyhook::MidHook g_state_switch_hook;
safetyhook::MidHook g_leave_countdown_hook;
safetyhook::MidHook g_step_forward_done_hook;
safetyhook::MidHook g_step_back_done_hook;
std::unordered_map<std::uintptr_t, SeenState> g_seen_states;
step_holds::StepHolds g_state_holds;

bool waits_for_frame_start(std::int32_t state, std::uint64_t update)
{
    return !machine_handover::frame_start(update) && !std::ranges::contains(states_on_both_updates, state);
}

void on_state_switch(safetyhook::Context& context)
{
    const std::uintptr_t select = context.ebp;
    const std::uint64_t update = frame_loop::updates();
    const std::int32_t state = select_state.get(select);
    const auto seen = g_seen_states.find(select);
    if (seen != g_seen_states.end() && seen->second.state != state) {
        g_state_holds.changed(select, seen->second.update);
    }
    g_seen_states[select] = {state, update};
    if (g_state_holds.held(select, update) || waits_for_frame_start(state, update)) {
        context.eip = game::address(state_switch_end);
    }
}

void on_leave_countdown_check(safetyhook::Context& context)
{
    if (!machine_handover::frame_start(frame_loop::updates()) && countdown.get(context.ebp) <= 0) {
        context.eip = game::address(leave_countdown_running);
    }
}

void on_step_done_check(safetyhook::Context& context)
{
    if (machine_handover::frame_start(frame_loop::updates()) && countdown.get(context.ebp) == 1) {
        countdown.set(context.ebp, 0);
    }
}

}

bool install()
{
    if (!game::matches(state_switch) || !game::matches(leave_countdown_check) || !game::matches(step_forward_done_check)
        || !game::matches(step_back_done_check)) {
        return false;
    }
    g_state_switch_hook = game::mid_hook_at(state_switch, on_state_switch);
    g_leave_countdown_hook = game::mid_hook_at(leave_countdown_check, on_leave_countdown_check);
    g_step_forward_done_hook = game::mid_hook_at(step_forward_done_check, on_step_done_check);
    g_step_back_done_hook = game::mid_hook_at(step_back_done_check, on_step_done_check);
    return g_state_switch_hook && g_leave_countdown_hook && g_step_forward_done_hook && g_step_back_done_hook;
}

}
