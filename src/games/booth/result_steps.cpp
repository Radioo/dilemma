#include "games/booth/result_steps.h"

#include "core/memory.h"
#include "features/step_holds.h"
#include "games/booth/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::booth::result_steps {

namespace {

constexpr CodeSite step_run{0x5F720, {0x83, 0xEC, 0x0C, 0x53, 0x55}};
constexpr CodeSite step_switch{0x5F7A8, {0xC6, 0x44, 0x24, 0x20, 0x00}};
constexpr std::uintptr_t passive_case_index = 5;
constexpr Field<std::int32_t> result_step{0x0C};

safetyhook::InlineHook g_step_run_hook;
safetyhook::MidHook g_step_switch_hook;
step_holds::StepHolds g_step_holds;

bool __stdcall hooked_step_run(std::uintptr_t result)
{
    const std::int32_t step = result_step.get(result);
    const bool finished = g_step_run_hook.stdcall<bool>(result);
    if (result_step.get(result) != step) {
        g_step_holds.changed(result, frame_loop::updates());
    }
    return finished;
}

void on_step_switch(safetyhook::Context& context)
{
    if (g_step_holds.held(context.ebp, frame_loop::updates())) {
        context.eax = passive_case_index;
    }
}

}

bool install()
{
    if (!game::matches(step_run) || !game::matches(step_switch)) {
        return false;
    }
    g_step_run_hook = game::inline_hook_at(step_run, &hooked_step_run);
    g_step_switch_hook = game::mid_hook_at(step_switch, on_step_switch);
    return g_step_run_hook && g_step_switch_hook;
}

}
