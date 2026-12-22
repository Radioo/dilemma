#include "features/knob_input.h"
#include "features/knob_queries.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::knob_queries {

namespace {

safetyhook::MidHook g_delta_hook;
safetyhook::MidHook g_delta_quarter_hook;

void only_return()
{
}

void answer(safetyhook::Context& ctx, int value)
{
    ctx.rax = static_cast<std::uint16_t>(value);
    ctx.rip = game::code_address(only_return);
}

void on_delta(safetyhook::Context& ctx)
{
    answer(ctx, knob_input::delta(static_cast<int>(ctx.rdx)));
}

void on_delta_quarter(safetyhook::Context& ctx)
{
    answer(ctx, knob_input::delta_quarter(static_cast<int>(ctx.rdx)));
}

}

bool matches(const Sites& sites)
{
    return game::matches(sites.delta) && game::matches(sites.delta_quarter);
}

bool install(const Sites& sites)
{
    g_delta_hook = game::mid_hook_at(sites.delta, on_delta);
    g_delta_quarter_hook = game::mid_hook_at(sites.delta_quarter, on_delta_quarter);
    return static_cast<bool>(g_delta_hook) && static_cast<bool>(g_delta_quarter_hook);
}

}
