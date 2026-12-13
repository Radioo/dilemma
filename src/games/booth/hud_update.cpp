#include "games/booth/hud_update.h"

#include "games/booth/fast_slow.h"
#include "games/booth/green_number.h"
#include "games/booth/play_offsets.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::booth::hud_update {

namespace {

constexpr CodeSite hud_update{0xAEF0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}};

safetyhook::InlineHook g_hud_update_hook;

void __stdcall hooked_hud_update(std::uintptr_t hud, int frame)
{
    g_hud_update_hook.stdcall<void>(hud, frame);
    green_number::update(hud);
    play_offsets::update(hud);
    fast_slow::show_latest_near(hud);
}

}

bool install()
{
    g_hud_update_hook = game::inline_hook_at(hud_update, &hooked_hud_update);
    return static_cast<bool>(g_hud_update_hook);
}

}
