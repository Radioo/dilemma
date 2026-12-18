#include "games/booth/install.h"

#include "dilemma_version.h"
#include "features/afp_clips.h"
#include "features/input_hold.h"
#include "features/knob_input.h"
#include "features/light_patterns.h"
#include "features/pin_digits.h"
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
#include "games/booth/menu_clock.h"
#include "games/booth/menu_motion.h"
#include "games/booth/menu_rate.h"
#include "games/booth/music_select_steps.h"
#include "games/booth/once_per_frame.h"
#include "games/booth/play_offsets.h"
#include "games/booth/result_steps.h"
#include "games/booth/saved_offsets.h"
#include "games/booth/scene_base.h"
#include "games/booth/screen_done.h"
#include "games/booth/sites.h"
#include "games/booth/song_end_steps.h"
#include "games/booth/song_frame_starts.h"
#include "games/booth/song_ticks.h"
#include "games/booth/sort_dial_rate.h"
#include "games/booth/state_frames.h"
#include "games/booth/status_reads.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <windows.h>

#include <format>

namespace dilemma::booth {

namespace {

constexpr light_patterns::Layout light_pattern_sites{{0x82830, {0x83, 0xEC, 0x20, 0x3B, 0x4E}}, 0x8287B};
constexpr pin_digits::Layout pin_digit_sites{
    .digit_entry{0x3D08C, {0x8B, 0x6E, 0x0C, 0x83, 0xFD}},
    .digit_entry_done{0x3D1C7, {0x5F, 0x5D, 0x5B, 0xC3, 0xCC}},
    .all_digits_typed{0x39BF0, {0x83, 0x78, 0x0C, 0x04, 0x1B}},
    .all_digits_typed_return = 0x39BF7,
};

constexpr input_hold::Layout input_hold_sites{
    .status_read{0x820EB, {0x0F, 0xB7, 0x4C, 0x24, 0x28}},
    .song_playing{layout::globals::game_work + layout::game_work::song_playing.offset},
    .scene{layout::globals::scene},
};

int frames_per_update()
{
    return frame_loop::full_rate() ? 1 : 2;
}

void install_music_select_holds()
{
    if (!music_select_steps::install()) {
        game_log::write("fps: unknown build, the music select moves on half a frame early");
    }
    if (!sort_dial_rate::install()) {
        game_log::write("fps: unknown build, the sort dial changes category on every update");
    }
}

void install_light_patterns()
{
    if (!light_patterns::install(light_pattern_sites, frame_loop::updates)) {
        game_log::write("fps: unknown build, the light patterns run twice as fast");
    }
}

void install_step_holds()
{
    if (!scene_base::install()) {
        game_log::write("fps: unknown build, scenes and flows run their steps on every update");
    }
    if (!input_hold::install(input_hold_sites, frame_loop::updates)) {
        game_log::write("fps: unknown build, menus read the controller on every update");
    }
    if (!pin_digits::install(pin_digit_sites, frame_loop::updates)) {
        game_log::write("fps: unknown build, the PIN screen sees a typed digit half a frame early");
    }
    if (!result_steps::install()) {
        game_log::write("fps: unknown build, the result screen moves on half a frame early");
    }
    install_music_select_holds();
    if (!screen_done::install()) {
        game_log::write("fps: unknown build, the music select and game screens finish half a frame early");
    }
    if (!song_end_steps::install()) {
        game_log::write("fps: unknown build, the clear overlay moves on half a frame early");
    }
    if (!once_per_frame::install()) {
        game_log::write("fps: unknown build, menu timers outside the screen states run twice as fast");
    }
    if (!status_reads::install()) {
        game_log::write("fps: unknown build, screens can see a credit or a network change half a frame early");
    }
    if (!menu_clock::install()) {
        game_log::write("fps: unknown build, menu timers tick on every update");
    }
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
    if (!song_frame_starts::install()) {
        game_log::write("fps: unknown build, the song can end half a frame early");
    }
    if (!state_frames::install()) {
        game_log::write("fps: unknown build, screen state timers not converted");
    }
    menu_rate::install();
    install_light_patterns();
    install_step_holds();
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
        audio::install_asio(config);
    }
    if (config.fps) {
        install_frame_rate();
    }
    install_input();
    install_hud();
}

}
