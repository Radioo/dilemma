#include "games/infinite_infection/menu_countdown.h"

#include "features/menu_countdown.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::infinite_infection::menu_countdown {

namespace {

constexpr CodeSite update{0x38C28, {0x80, 0x7B, 0x5A, 0x00, 0x0F}};
constexpr std::uintptr_t counting_state = 0x39590;

namespace menu_timer {
constexpr Field<std::uintptr_t> state{0x04};
constexpr Field<std::uint8_t> running_out{0x5A};
constexpr Field<std::int32_t> seconds_left{0x60};
}

safetyhook::MidHook g_update_hook;

void on_update(safetyhook::Context& ctx)
{
    if (menu_timer::running_out.get(ctx.ebx) == 0 && menu_timer::state.get(ctx.ebx) == game::address(counting_state)) {
        dilemma::menu_countdown::see(menu_timer::seconds_left.get(ctx.ebx));
    }
}

}

bool install()
{
    g_update_hook = game::mid_hook_at(update, on_update);
    return static_cast<bool>(g_update_hook);
}

}
