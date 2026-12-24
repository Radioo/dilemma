#include "features/pin_box.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

namespace dilemma::pin_box {

namespace {

safetyhook::MidHook g_update_hook;

void on_update(safetyhook::Context& ctx)
{
    if (const std::optional<std::uint32_t> digits = digits_after_erasing(ctx.esi)) {
        ctx.ebp = *digits;
    }
}

}

bool install(const CodeSite& open_box_update)
{
    g_update_hook = game::mid_hook_at(open_box_update, on_update);
    return static_cast<bool>(g_update_hook);
}

}
