#include "features/light_patterns.h"

#include "core/carried_request.h"
#include "core/units.h"
#include "features/machine_handover.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::light_patterns {

namespace {

std::uintptr_t g_pattern_step_return = 0;
UpdateCount g_updates = nullptr;
safetyhook::MidHook g_pattern_step_hook;
CarriedRequest g_restart;

void on_pattern_step(safetyhook::Context& ctx)
{
    const std::uint64_t update = g_updates();
    const bool restart = (ctx.edx & units::low_byte_mask) != 0;
    if (machine_handover::frame_start(update)) {
        ctx.edx |= g_restart.take(update) ? 1U : 0U;
        return;
    }
    if (restart) {
        g_restart.carry(update);
    }
    ctx.eip = game::address(g_pattern_step_return);
}

}

bool install(const Layout& layout, UpdateCount updates)
{
    if (!game::matches(layout.pattern_step)) {
        return false;
    }
    g_pattern_step_return = layout.pattern_step_return;
    g_updates = updates;
    g_pattern_step_hook = game::mid_hook_at(layout.pattern_step, on_pattern_step);
    return static_cast<bool>(g_pattern_step_hook);
}

}
