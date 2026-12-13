#include "games/booth/afp_rate.h"

#include "hook/game_module.h"

#include "games/booth/afp_layout.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::booth::afp_rate {

namespace {

namespace layout = afp_layout;

std::uintptr_t g_libafp = 0;
safetyhook::MidHook g_clip_flags_hook;
safetyhook::InlineHook g_tree_clear_hook;

bool moved_without_frame_step()
{
    const std::uintptr_t layer = layout::module::advancing_layer.get(g_libafp);
    return layer != 0 && layout::layer::frame_step.get(layer) == 0 && layout::layer::speed.get(layer) != 0.0f
        && (layout::layer::attributes.get(layer) & layout::layer::frozen) == 0;
}

void on_clip_flags_update(safetyhook::Context& ctx)
{
    if ((ctx.edx & layout::object::just_created) != 0 && moved_without_frame_step()) {
        ctx.eax |= layout::object::just_created;
    }
}

int __cdecl clear_new_clips(std::uintptr_t clip)
{
    return moved_without_frame_step() ? 0 : g_tree_clear_hook.ccall<int>(clip);
}

}

bool install(HMODULE libafp_module)
{
    g_libafp = game::module_base(libafp_module);
    const CodeSite& flags_update = layout::code::clip_flags_update;
    const CodeSite& tree_clear = layout::code::clip_tree_clear_new;
    if (!flags_update.matches(g_libafp) || !tree_clear.matches(g_libafp)) {
        return false;
    }
    g_clip_flags_hook = game::mid_hook_address(flags_update.address(g_libafp), on_clip_flags_update);
    g_tree_clear_hook = game::inline_hook_address(tree_clear.address(g_libafp), &clear_new_clips);
    return static_cast<bool>(g_clip_flags_hook) && static_cast<bool>(g_tree_clear_hook);
}

}
