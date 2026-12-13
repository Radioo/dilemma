#include "games/infinite_infection/scene_base.h"

#include "features/scene_phases.h"
#include "games/infinite_infection/frame_loop.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::infinite_infection::scene_base {

namespace {

constexpr CodeSite scene_update{0xD5240, {0x53, 0x56, 0x57, 0x8B, 0xF9}};

safetyhook::InlineHook g_scene_update_hook;

int __fastcall hooked_scene_update(std::uintptr_t scene, void*, int a, int b)
{
    return scene_phases::update_holding_pass_through_phases(g_scene_update_hook, {scene, a, b}, frame_loop::updates());
}

}

bool install()
{
    if (!game::matches(scene_update)) {
        return false;
    }
    g_scene_update_hook = game::inline_hook_at(scene_update, &hooked_scene_update);
    return static_cast<bool>(g_scene_update_hook);
}

}
