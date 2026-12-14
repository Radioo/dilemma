#include "games/booth/music_select_steps.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "features/step_holds.h"
#include "games/booth/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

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

struct SeenState {
    std::int32_t state;
    std::uint64_t update;
};

safetyhook::MidHook g_state_switch_hook;
safetyhook::MidHook g_leave_countdown_hook;
std::unordered_map<std::uintptr_t, SeenState> g_seen_states;
step_holds::StepHolds g_state_holds;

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
    if (g_state_holds.held(select, update)) {
        context.eip = game::address(state_switch_end);
    }
}

void on_leave_countdown_check(safetyhook::Context& context)
{
    if (!machine_handover::frame_start(frame_loop::updates()) && countdown.get(context.ebp) <= 0) {
        context.eip = game::address(leave_countdown_running);
    }
}

}

bool install()
{
    if (!game::matches(state_switch) || !game::matches(leave_countdown_check)) {
        return false;
    }
    g_state_switch_hook = game::mid_hook_at(state_switch, on_state_switch);
    g_leave_countdown_hook = game::mid_hook_at(leave_countdown_check, on_leave_countdown_check);
    return g_state_switch_hook && g_leave_countdown_hook;
}

}
