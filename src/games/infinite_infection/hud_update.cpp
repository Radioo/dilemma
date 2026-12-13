#include "games/infinite_infection/hud_update.h"

#include "games/infinite_infection/fast_slow.h"
#include "games/infinite_infection/play_offsets.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::infinite_infection::hud_update {

namespace {

constexpr CodeSite hud_update{0xB5B0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}};

safetyhook::InlineHook g_hud_update_hook;

void __stdcall hooked_hud_update(std::uintptr_t hud, int frame)
{
    g_hud_update_hook.stdcall<void>(hud, frame);
    fast_slow::show_latest_near(hud);
    play_offsets::update(hud);
}

}

bool install()
{
    g_hud_update_hook = game::inline_hook_at(hud_update, &hooked_hud_update);
    return static_cast<bool>(g_hud_update_hook);
}

}
