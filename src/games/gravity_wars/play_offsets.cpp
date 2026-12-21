#include "games/gravity_wars/play_offsets.h"

#include "core/song_position.h"
#include "core/units.h"
#include "features/asio_device.h"
#include "features/play_offsets.h"
#include "features/tick_units.h"
#include "games/gravity_wars/offset_layout.h"
#include "games/gravity_wars/offset_readouts.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>
#include <optional>

namespace dilemma::gravity_wars::play_offsets {

namespace {

namespace offsets = dilemma::play_offsets;
namespace layout = offset_layout;

constexpr CodeSite timing_adjust_apply{0x1147C0, {0x8B, 0x44, 0x24, 0x04, 0x3D}};
constexpr CodeSite song_position_read{0x123740, {0xB8, 0x01, 0x00, 0x00, 0x00}};
constexpr CodeSite game_timing_editor_open{0x11A082, {0xE8, 0x19, 0xA9, 0x03, 0x00}};
constexpr CodeSite game_timing_shown{0x1198E3, {0xE8, 0xF8, 0x1F, 0x08, 0x00}};
constexpr CodeSite hi_speed_update{0x1B5C0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}};
constexpr CodeSite hi_speed_destroy{0x1B440, {0x6A, 0xFF, 0x68, 0x98, 0xC8}};
constexpr std::int32_t first_song_phase = 2;

safetyhook::InlineHook g_timing_adjust_hook;
safetyhook::InlineHook g_song_position_hook;
safetyhook::InlineHook g_hi_speed_update_hook;
safetyhook::InlineHook g_hi_speed_destroy_hook;
std::optional<double> g_applied_delay;

double delay_ticks()
{
    return static_cast<double>(offsets::value(offsets::audio) + offsets::value(offsets::video))
        * tick_units::stock_ticks_per_second / units::milliseconds_per_second;
}

void apply_video_delay()
{
    const double delay = delay_ticks();
    g_applied_delay = delay;
    layout::globals::player_draw_offset.set(-delay);
    layout::globals::draw_offset.set(
        layout::globals::machine_draw_offset.get() + layout::globals::monitor_draw_offset.get() - delay);
}

void __cdecl hooked_timing_adjust_apply(std::int32_t)
{
    apply_video_delay();
}

std::int32_t __cdecl hooked_song_position_read()
{
    const auto played = g_song_position_hook.ccall<std::int32_t>();
    const std::int32_t heard
        = song_position::heard_ms(played, offsets::value(offsets::audio) + asio_device::offset_ms());
    layout::globals::song_position_ms.set(heard);
    return heard;
}

bool __fastcall game_timing_editor_closed(int)
{
    return false;
}

std::int32_t __cdecl no_game_timing()
{
    return 0;
}

bool first_track()
{
    const std::uintptr_t results = layout::globals::credit_results.get();
    return results != 0 && layout::credit_results::tracks.get(results) == 0;
}

void follow(std::uintptr_t hi_speed)
{
    const std::uintptr_t hud = layout::cLcHiSpeed::hud.get(hi_speed);
    const std::uintptr_t device = layout::globals::card_unit_device.get();
    offsets::follow({.matching = hud != 0 && layout::game_hud::phase.get(hud) < first_song_phase,
        .first_track = first_track(),
        .held = device != 0 ? std::optional{layout::CCardUnitDevice::keys_held.get(device)} : std::nullopt,
        .audio_editable = true});
    if (g_applied_delay != delay_ticks()) {
        apply_video_delay();
    }
}

int __fastcall hooked_hi_speed_update(std::uintptr_t hi_speed, int)
{
    const int result = g_hi_speed_update_hook.thiscall<int>(hi_speed);
    follow(hi_speed);
    offset_readouts::show(hi_speed);
    return result;
}

void __fastcall hooked_hi_speed_destroy(std::uintptr_t hi_speed, int)
{
    offset_readouts::release(hi_speed);
    g_hi_speed_destroy_hook.thiscall<void>(hi_speed);
}

}

bool install()
{
    if (!game::matches(timing_adjust_apply) || !game::matches(song_position_read)
        || !game::matches(game_timing_editor_open) || !game::matches(game_timing_shown)
        || !game::matches(hi_speed_update) || !game::matches(hi_speed_destroy)) {
        return false;
    }
    g_timing_adjust_hook = game::inline_hook_at(timing_adjust_apply, &hooked_timing_adjust_apply);
    g_song_position_hook = game::inline_hook_at(song_position_read, &hooked_song_position_read);
    game::redirect_call(game_timing_editor_open, &game_timing_editor_closed);
    game::redirect_call(game_timing_shown, &no_game_timing);
    g_hi_speed_update_hook = game::inline_hook_at(hi_speed_update, &hooked_hi_speed_update);
    g_hi_speed_destroy_hook = game::inline_hook_at(hi_speed_destroy, &hooked_hi_speed_destroy);
    return true;
}

}
