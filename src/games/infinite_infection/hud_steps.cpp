#include "games/infinite_infection/hud_steps.h"

#include "core/memory.h"
#include "features/step_holds.h"
#include "games/infinite_infection/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::infinite_infection::hud_steps {

namespace {

constexpr CodeSite step_advance{0xBF50, {0x53, 0x55, 0x8B, 0x6C, 0x24}};
constexpr CodeSite step_switch{0xB754, {0x83, 0xF8, 0x06, 0x0F, 0x87}};
constexpr std::uintptr_t step_switch_default = 0xBD1F;
constexpr Field<std::int32_t> hud_step{0x264};

safetyhook::InlineHook g_step_advance_hook;
safetyhook::MidHook g_step_switch_hook;
step_holds::StepHolds g_step_holds;

int __stdcall hooked_step_advance(std::uintptr_t hud)
{
    const std::int32_t step = hud_step.get(hud);
    const int result = g_step_advance_hook.stdcall<int>(hud);
    if (hud_step.get(hud) != step) {
        g_step_holds.changed(hud, frame_loop::updates());
    }
    return result;
}

void on_step_switch(safetyhook::Context& context)
{
    if (g_step_holds.held(context.ebx, frame_loop::updates())) {
        context.eip = game::address(step_switch_default);
    }
}

}

bool install()
{
    if (!game::matches(step_advance) || !game::matches(step_switch)) {
        return false;
    }
    g_step_advance_hook = game::inline_hook_at(step_advance, &hooked_step_advance);
    g_step_switch_hook = game::mid_hook_at(step_switch, on_step_switch);
    return g_step_advance_hook && g_step_switch_hook;
}

}
