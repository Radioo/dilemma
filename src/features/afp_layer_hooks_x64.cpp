#include "features/afp_layer_hooks.h"

#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::afp_layer_hooks {

namespace {

Callbacks g_callbacks{};
safetyhook::InlineHook g_draw_hook;
safetyhook::MidHook g_created_hook;

void hooked_draw(std::uintptr_t layer)
{
    const bool shown = g_callbacks.before_draw(layer);
    g_draw_hook.call<void>(layer);
    if (shown) {
        g_callbacks.after_draw();
    }
}

void on_object_created(safetyhook::Context& ctx)
{
    g_callbacks.object_created(ctx.rbx);
}

}

bool install(std::uintptr_t libafp, const afp_layer_builds::LayerBuild& build, const Callbacks& callbacks)
{
    if (!build.layer_draw.matches(libafp) || !build.object_create.matches(libafp)) {
        return false;
    }
    g_callbacks = callbacks;
    g_created_hook = game::mid_hook_address(build.object_create.address(libafp), on_object_created);
    g_draw_hook = game::inline_hook_address(build.layer_draw.address(libafp), &hooked_draw);
    return static_cast<bool>(g_created_hook) && static_cast<bool>(g_draw_hook);
}

}
