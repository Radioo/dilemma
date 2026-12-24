#include "games/booth/menu_countdown.h"

#include "features/menu_countdown.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::booth::menu_countdown {

namespace {

constexpr CodeSite update{0x4EEB8, {0x80, 0x7E, 0x24, 0x00, 0x0F}};

namespace cBottomTimer {
constexpr Field<std::int32_t> phase{0x10};
constexpr Field<std::uint8_t> running{0x24};
constexpr Field<std::int32_t> milliseconds_left{0x30};
}

constexpr std::int32_t counting = 1;
constexpr int milliseconds_per_second = 1000;

safetyhook::MidHook g_update_hook;

void on_update(safetyhook::Context& ctx)
{
    if (cBottomTimer::running.get(ctx.esi) == 0 || cBottomTimer::phase.get(ctx.esi) != counting) {
        return;
    }
    dilemma::menu_countdown::see(cBottomTimer::milliseconds_left.get(ctx.esi) / milliseconds_per_second);
}

}

bool install()
{
    g_update_hook = game::mid_hook_at(update, on_update);
    return static_cast<bool>(g_update_hook);
}

}
