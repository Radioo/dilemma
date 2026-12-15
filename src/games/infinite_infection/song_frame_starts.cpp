#include "games/infinite_infection/song_frame_starts.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "features/tick_units.h"
#include "games/infinite_infection/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::infinite_infection::song_frame_starts {

namespace {

constexpr CodeSite tick_stored{0x8D07B, {0xE8, 0xE0, 0x40, 0x05, 0x00}};
constexpr Field<std::int32_t> stored_tick{0x18};
constexpr CodeSite laser_alert_check{0x8D6E2, {0x8B, 0x4D, 0x58, 0x80, 0x7C}};
constexpr std::uintptr_t laser_alert_checked = 0x8D71E;
constexpr CodeSite song_starting{0x8D792, {0xE8, 0x39, 0x78, 0x04, 0x00}};
constexpr std::uintptr_t song_starting_done = 0x8D7A6;
constexpr CodeSite lasers_dropped_check{0x8E8B2, {0x74, 0x08, 0x89, 0x44, 0x24}};
constexpr std::uintptr_t lasers_kept = 0x8E8BC;
constexpr Field<std::uint8_t> song_over{0x150};

safetyhook::MidHook g_tick_stored_hook;
safetyhook::MidHook g_laser_alert_check_hook;
safetyhook::MidHook g_song_starting_hook;
safetyhook::MidHook g_lasers_dropped_check_hook;
bool g_song_over_at_frame_start = false;

bool frame_start()
{
    return machine_handover::frame_start(frame_loop::updates());
}

void on_tick_stored(safetyhook::Context& ctx)
{
    stored_tick.set(ctx.esp, tick_units::whole_frame_ticks(static_cast<std::int32_t>(ctx.edi)));
}

void on_laser_alert_check(safetyhook::Context& ctx)
{
    if (!frame_start()) {
        ctx.eip = game::address(laser_alert_checked);
    }
}

void on_song_starting(safetyhook::Context& ctx)
{
    if (!frame_start()) {
        ctx.eip = game::address(song_starting_done);
    }
}

void on_lasers_dropped_check(safetyhook::Context& ctx)
{
    if (frame_start()) {
        g_song_over_at_frame_start = song_over.get(ctx.edx) != 0;
    } else if (!g_song_over_at_frame_start) {
        ctx.eip = game::address(lasers_kept);
    }
}

}

bool install()
{
    if (!game::matches(tick_stored) || !game::matches(laser_alert_check) || !game::matches(song_starting)
        || !game::matches(lasers_dropped_check)) {
        return false;
    }
    g_tick_stored_hook = game::mid_hook_at(tick_stored, on_tick_stored);
    g_laser_alert_check_hook = game::mid_hook_at(laser_alert_check, on_laser_alert_check);
    g_song_starting_hook = game::mid_hook_at(song_starting, on_song_starting);
    g_lasers_dropped_check_hook = game::mid_hook_at(lasers_dropped_check, on_lasers_dropped_check);
    return g_tick_stored_hook && g_laser_alert_check_hook && g_song_starting_hook && g_lasers_dropped_check_hook;
}

}
