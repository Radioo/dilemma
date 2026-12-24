#include "games/vivid_wave/menu_countdown.h"

#include "features/menu_countdown.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::vivid_wave::menu_countdown {

namespace {

constexpr CodeSite counting{0x3FC9A6, {0x80, 0x7B, 0x61, 0x00, 0x0F}};

namespace menu_timer {
constexpr Field<std::uint8_t> running_out{0x61};
constexpr Field<std::int32_t> seconds_left{0x68};
}

safetyhook::MidHook g_counting_hook;

void on_counting(safetyhook::Context& ctx)
{
    if (menu_timer::running_out.get(ctx.rbx) == 0) {
        dilemma::menu_countdown::see(menu_timer::seconds_left.get(ctx.rbx));
    }
}

}

bool install()
{
    g_counting_hook = game::mid_hook_at(counting, on_counting);
    return static_cast<bool>(g_counting_hook);
}

}
