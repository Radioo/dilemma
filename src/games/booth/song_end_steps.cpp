#include "games/booth/song_end_steps.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "games/booth/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::booth::song_end_steps {

namespace {

constexpr std::array overlay_step_checks{
    CodeSite{0xC68E, {0x84, 0xC0, 0x0F, 0x84, 0x5C}},
    CodeSite{0xC77D, {0x81, 0xBB, 0xCC, 0x00, 0x00}},
    CodeSite{0xC858, {0x83, 0xBB, 0xCC, 0x00, 0x00}},
};
constexpr std::uintptr_t overlay_step_waits = 0xC8F2;

std::array<safetyhook::MidHook, overlay_step_checks.size()> g_overlay_step_hooks;

void on_overlay_step_check(safetyhook::Context& context)
{
    if (!machine_handover::frame_start(frame_loop::updates())) {
        context.eip = game::address(overlay_step_waits);
    }
}

}

bool install()
{
    if (!std::ranges::all_of(overlay_step_checks, [](const CodeSite& site) { return game::matches(site); })) {
        return false;
    }
    bool installed = true;
    for (std::size_t index = 0; index < overlay_step_checks.size(); ++index) {
        g_overlay_step_hooks[index] = game::mid_hook_at(overlay_step_checks[index], on_overlay_step_check);
        installed = installed && g_overlay_step_hooks[index];
    }
    return installed;
}

}
