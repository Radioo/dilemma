#include "games/booth/install.h"

#include "dilemma_version.h"
#include "features/afp_clips.h"
#include "features/knob_input.h"
#include "games/booth/afp_interp.h"
#include "games/booth/afp_objects.h"
#include "games/booth/afp_rate.h"
#include "games/booth/audio.h"
#include "games/booth/fast_slow.h"
#include "games/booth/frame_loop.h"
#include "games/booth/game_layout.h"
#include "games/booth/gameplay_rate.h"
#include "games/booth/hi_speed_limit.h"
#include "games/booth/hud_update.h"
#include "games/booth/lobby_jump.h"
#include "games/booth/menu_motion.h"
#include "games/booth/menu_rate.h"
#include "games/booth/play_offsets.h"
#include "games/booth/saved_offsets.h"
#include "games/booth/sites.h"
#include "games/booth/song_ticks.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <windows.h>

#include <format>

namespace dilemma::booth {

namespace {

int frames_per_update()
{
    return frame_loop::full_rate() ? 1 : 2;
}

void install_frame_rate()
{
    const HMODULE libafp = GetModuleHandleA("libafp-win32.dll");
    if (libafp == nullptr || !frame_loop::game_matches()) {
        game_log::write("fps: unknown build, frame rate patch not installed");
        return;
    }
    const bool afp_interpolation = afp_interp::install(libafp);
    if (afp_interpolation) {
        menu_motion::install();
    }
    frame_loop::install(afp_interpolation);
    gameplay_rate::install();
    if (!song_ticks::install()) {
        game_log::write("fps: unknown build, songs keep 1/60 s ticks");
    }
    menu_rate::install();
    if (!afp_rate::install(libafp)) {
        game_log::write("fps: unknown libafp build, new AFP clips are not held for their first frame");
    }
}

void install_input()
{
    if (!knob_input::install(sites::knob_input, frames_per_update)) {
        game_log::write("knobs: unknown build, knob handling not installed");
    }
    if (!hi_speed_limit::install()) {
        game_log::write("hi-speed: unknown build, hi-speed stays limited to 5.0");
    }
    if (!lobby_jump::install()) {
        game_log::write("lobbies: unknown build, BT-D does not jump to songs with a lobby");
    }
}

void install_hud()
{
    const HMODULE libafp = game::wait_for_module("libafp-win32.dll");
    if (!afp_objects::install(libafp)
        || !afp_clips::install(libafp, {.valid = afp_objects::valid, .parent = afp_objects::parent})) {
        game_log::write("hud: unknown libafp build, green number and FAST/SLOW not shown");
        return;
    }
    if (!hud_update::install()) {
        game_log::write("hud: unknown build, green number and in-song FAST/SLOW not shown");
    }
    if (!fast_slow::install()) {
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
    game_log::write(std::format("dilemma {}", version));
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
