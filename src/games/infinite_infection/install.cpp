#include "games/infinite_infection/install.h"

#include "features/afp_clips.h"
#include "features/knob_input.h"
#include "games/infinite_infection/afp_objects.h"
#include "games/infinite_infection/audio.h"
#include "games/infinite_infection/fast_slow.h"
#include "games/infinite_infection/frame_cues.h"
#include "games/infinite_infection/frame_loop.h"
#include "games/infinite_infection/game_layout.h"
#include "games/infinite_infection/gameplay_rate.h"
#include "games/infinite_infection/hi_speed_limit.h"
#include "games/infinite_infection/hud_update.h"
#include "games/infinite_infection/menu_rate.h"
#include "games/infinite_infection/play_offsets.h"
#include "games/infinite_infection/saved_offsets.h"
#include "games/infinite_infection/scene_base.h"
#include "games/infinite_infection/sites.h"
#include "games/infinite_infection/song_ticks.h"
#include "games/infinite_infection/state_formulas.h"
#include "games/infinite_infection/state_frames.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <windows.h>

namespace dilemma::infinite_infection {

namespace {

constexpr int frames_per_stock_update = 2;
constexpr int frames_per_full_rate_update = 1;

bool g_full_rate = false;

int frames_per_update()
{
    return g_full_rate ? frames_per_full_rate_update : frames_per_stock_update;
}

void install_full_rate_parts(HMODULE libafp)
{
    if (!state_frames::install() || !state_formulas::install() || !scene_base::install()) {
        game_log::write("fps: unknown build, screen state timers not converted");
    }
    if (!song_ticks::install()) {
        game_log::write("fps: unknown build, songs keep 1/60 s ticks");
    }
    if (!gameplay_rate::install()) {
        game_log::write("fps: unknown build, song screen timers not converted");
    }
    if (!menu_rate::install()) {
        game_log::write("fps: unknown build, network steps, sound fades and button repeats run twice as fast");
    }
    if (!frame_cues::install(libafp)) {
        game_log::write("fps: unknown libafp build, AFP frame cues can fire twice");
    }
}

void install_frame_rate()
{
    const HMODULE libafp = game::wait_for_module("libafp-win32.dll");
    g_full_rate = frame_loop::install(libafp);
    if (!g_full_rate) {
        game_log::write("fps: unknown build, frame rate patch not installed");
        return;
    }
    install_full_rate_parts(libafp);
}

void install_input()
{
    if (!knob_input::install(sites::knob_input, frames_per_update)) {
        game_log::write("knobs: unknown build, knob handling not installed");
    }
    if (!hi_speed_limit::install()) {
        game_log::write("hi-speed: unknown build, hi-speed stays limited to 6.0");
    }
}

void install_hud()
{
    const HMODULE libafp = game::wait_for_module("libafp-win32.dll");
    if (!afp_objects::install(libafp)
        || !afp_clips::install(libafp, {.valid = afp_objects::valid, .parent = afp_objects::parent})) {
        game_log::write("hud: unknown libafp build, FAST/SLOW not shown");
        return;
    }
    if (!hud_update::install()) {
        game_log::write("hud: unknown build, in-song FAST/SLOW not shown");
    }
    if (!fast_slow::install(game::wait_for_module("libafputils-win32.dll"))) {
        game_log::write("hud: unknown build, FAST/SLOW not shown");
    }
    if (!play_offsets::install()) {
        game_log::write("offsets: unknown build, audio and video offsets not installed");
        return;
    }
    if (!saved_offsets::install()) {
        game_log::write("offsets: unknown build, audio and video offsets are not saved on the server");
    }
}

}

void install(const Config& config)
{
    game_log::attach(layout::globals::log_body_misc_import);
    if (config.audio_backend == AudioBackend::asio) {
        audio::install_asio(config.asio_device, config.audio_offset_ms);
    }
    if (config.fps) {
        install_frame_rate();
    }
    install_input();
    install_hud();
}

}
