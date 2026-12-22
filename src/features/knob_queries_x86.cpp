#include "features/knob_input.h"
#include "features/knob_queries.h"
#include "hook/game_module.h"

namespace dilemma::knob_queries {

namespace {

safetyhook::InlineHook g_delta_hook;
safetyhook::InlineHook g_delta_quarter_hook;

int __cdecl delta(int knob)
{
    return knob_input::delta(knob);
}

int __cdecl delta_quarter(int knob)
{
    return knob_input::delta_quarter(knob);
}

__declspec(naked) void delta_thunk()
{
    __asm {
        push eax
        call delta
        add esp, 4
        ret
    }
}

__declspec(naked) void delta_quarter_thunk()
{
    __asm {
        push eax
        call delta_quarter
        add esp, 4
        ret
    }
}

}

bool matches(const Sites& sites)
{
    return game::matches(sites.delta) && game::matches(sites.delta_quarter);
}

bool install(const Sites& sites)
{
    g_delta_hook = game::inline_hook_at(sites.delta, &delta_thunk);
    g_delta_quarter_hook = game::inline_hook_at(sites.delta_quarter, &delta_quarter_thunk);
    return static_cast<bool>(g_delta_hook) && static_cast<bool>(g_delta_quarter_hook);
}

}
