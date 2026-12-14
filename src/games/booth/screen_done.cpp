#include "games/booth/screen_done.h"

#include "core/memory.h"
#include "features/step_holds.h"
#include "games/booth/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::booth::screen_done {

namespace {

constexpr std::array screen_updates{
    CodeSite{0x454A0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}},
    CodeSite{0x55EE0, {0x53, 0x56, 0x8B, 0xF1, 0xE8}},
};
constexpr Field<std::uintptr_t> screen_progress{0x1C};
constexpr Field<std::int32_t> progress_step{0x4};

std::array<safetyhook::InlineHook, screen_updates.size()> g_screen_update_hooks;
step_holds::StepHolds g_step_holds;

std::int32_t screen_step(std::uintptr_t screen)
{
    return progress_step.get(screen_progress.get(screen));
}

template <std::size_t Index> int __fastcall hooked_screen_update(std::uintptr_t screen, void*)
{
    const std::uint64_t update = frame_loop::updates();
    const bool held = g_step_holds.held(screen, update);
    const std::int32_t step = screen_step(screen);
    const int done = g_screen_update_hooks[Index].thiscall<int>(screen);
    if (screen_step(screen) != step) {
        g_step_holds.changed(screen, update);
    }
    return held ? 0 : done;
}

constexpr std::array screen_update_handlers{&hooked_screen_update<0>, &hooked_screen_update<1>};

}

bool install()
{
    if (!std::ranges::all_of(screen_updates, [](const CodeSite& site) { return game::matches(site); })) {
        return false;
    }
    bool installed = true;
    for (std::size_t index = 0; index < screen_updates.size(); ++index) {
        g_screen_update_hooks[index] = game::inline_hook_at(screen_updates[index], screen_update_handlers[index]);
        installed = installed && g_screen_update_hooks[index];
    }
    return installed;
}

}
