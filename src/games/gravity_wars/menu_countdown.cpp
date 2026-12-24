#include "games/gravity_wars/menu_countdown.h"

#include "features/menu_countdown.h"
#include "games/gravity_wars/edition.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::gravity_wars::menu_countdown {

namespace {

constexpr PerEdition<CodeSite> update{
    .gravity_wars{0x75738, {0x80, 0x7B, 0x5A, 0x00, 0x0F}},
    .heavenly_haven{0x78568, {0x80, 0x7B, 0x5A, 0x00, 0x0F}},
};
constexpr PerEdition<std::uintptr_t> counting_state{.gravity_wars = 0x761D0, .heavenly_haven = 0x79090};

namespace menu_timer {
constexpr Field<std::uintptr_t> state{0x04};
constexpr Field<std::uint8_t> running_out{0x5A};
constexpr Field<std::int32_t> seconds_left{0x60};
}

safetyhook::MidHook g_update_hook;

void on_update(safetyhook::Context& ctx)
{
    if (menu_timer::running_out.get(ctx.ebx) == 0 && menu_timer::state.get(ctx.ebx) == game::address(*counting_state)) {
        dilemma::menu_countdown::see(menu_timer::seconds_left.get(ctx.ebx));
    }
}

}

bool install()
{
    g_update_hook = game::mid_hook_at(*update, on_update);
    return static_cast<bool>(g_update_hook);
}

}
