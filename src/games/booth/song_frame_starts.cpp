#include "games/booth/song_frame_starts.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "features/tick_units.h"
#include "games/booth/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::booth::song_frame_starts {

namespace {

constexpr CodeSite tick_stored{0x5715F, {0xE8, 0xBC, 0xD3, 0x02, 0x00}};
constexpr Field<std::int32_t> stored_tick{0x18};
constexpr CodeSite laser_alert_check{0x575ED, {0x8B, 0x4D, 0x24, 0x80, 0x7C}};
constexpr std::uintptr_t laser_alert_checked = 0x57629;

safetyhook::MidHook g_tick_stored_hook;
safetyhook::MidHook g_laser_alert_check_hook;

void on_tick_stored(safetyhook::Context& ctx)
{
    stored_tick.set(ctx.esp, tick_units::whole_frame_ticks(static_cast<std::int32_t>(ctx.edi)));
}

void on_laser_alert_check(safetyhook::Context& ctx)
{
    if (!machine_handover::frame_start(frame_loop::updates())) {
        ctx.eip = game::address(laser_alert_checked);
    }
}

}

bool install()
{
    if (!game::matches(tick_stored) || !game::matches(laser_alert_check)) {
        return false;
    }
    g_tick_stored_hook = game::mid_hook_at(tick_stored, on_tick_stored);
    g_laser_alert_check_hook = game::mid_hook_at(laser_alert_check, on_laser_alert_check);
    return g_tick_stored_hook && g_laser_alert_check_hook;
}

}
