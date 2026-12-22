#include "features/afp_layer_hooks.h"

#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::afp_layer_hooks {

namespace {

Callbacks g_callbacks{};
safetyhook::InlineHook g_draw_hook;
safetyhook::InlineHook g_create_hook;

int __cdecl hooked_draw(std::uintptr_t layer)
{
    const bool shown = g_callbacks.before_draw(layer);
    const int result = register_calls::eax_of_eax_call(g_draw_hook.trampoline().address(), layer);
    if (shown) {
        g_callbacks.after_draw();
    }
    return result;
}

__declspec(naked) void draw_thunk()
{
    __asm {
        push eax
        call hooked_draw
        add esp, 4
        ret
    }
}

std::uintptr_t __cdecl hooked_create()
{
    const auto object = g_create_hook.ccall<std::uintptr_t>();
    g_callbacks.object_created(object);
    return object;
}

}

bool install(std::uintptr_t libafp, const afp_layer_builds::LayerBuild& build, const Callbacks& callbacks)
{
    if (!build.layer_draw.matches(libafp) || !build.object_create.matches(libafp)) {
        return false;
    }
    g_callbacks = callbacks;
    g_create_hook = game::inline_hook_address(build.object_create.address(libafp), &hooked_create);
    g_draw_hook = game::inline_hook_address(build.layer_draw.address(libafp), &draw_thunk);
    return static_cast<bool>(g_create_hook) && static_cast<bool>(g_draw_hook);
}

}
