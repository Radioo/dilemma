#include "games/infinite_infection/install.h"

#include "dilemma_version.h"
#include "features/afp_clips.h"
#include "features/afp_frame_writes.h"
#include "features/afp_layer_interp.h"
#include "features/asio_device.h"
#include "features/boot_version_row.h"
#include "features/input_hold.h"
#include "features/knob_input.h"
#include "features/light_patterns.h"
#include "features/pin_digits.h"
#include "features/release_screen.h"
#include "games/infinite_infection/afp_objects.h"
#include "games/infinite_infection/fast_slow.h"
#include "games/infinite_infection/frame_cues.h"
#include "games/infinite_infection/frame_loop.h"
#include "games/infinite_infection/game_layout.h"
#include "games/infinite_infection/gameplay_rate.h"
#include "games/infinite_infection/hi_speed_limit.h"
#include "games/infinite_infection/hud_steps.h"
#include "games/infinite_infection/hud_update.h"
#include "games/infinite_infection/known_files.h"
#include "games/infinite_infection/lane_wobble.h"
#include "games/infinite_infection/laser_scroll.h"
#include "games/infinite_infection/letter_pictures.h"
#include "games/infinite_infection/lobby_jump.h"
#include "games/infinite_infection/menu_glides.h"
#include "games/infinite_infection/menu_rate.h"
#include "games/infinite_infection/once_per_frame.h"
#include "games/infinite_infection/package_download.h"
#include "games/infinite_infection/play_offsets.h"
#include "games/infinite_infection/saved_offsets.h"
#include "games/infinite_infection/scene_base.h"
#include "games/infinite_infection/sites.h"
#include "games/infinite_infection/song_end.h"
#include "games/infinite_infection/song_frame_starts.h"
#include "games/infinite_infection/song_previews.h"
#include "games/infinite_infection/song_ticks.h"
#include "games/infinite_infection/stage_loading.h"
#include "games/infinite_infection/state_formulas.h"
#include "games/infinite_infection/state_frames.h"
#include "games/infinite_infection/status_reads.h"
#include "games/infinite_infection/sub_screen.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <windows.h>

#include <format>

namespace dilemma::infinite_infection {

namespace {

constexpr int frames_per_stock_update = 2;
constexpr int frames_per_full_rate_update = 1;

bool g_full_rate = false;

constexpr input_hold::Layout input_hold_sites{
    .status_read{0xDE88B, {0x0F, 0xB7, 0x4C, 0x24, 0x28}},
    .song_playing{layout::globals::game_work + layout::game_work::song_playing.offset},
    .scene{layout::globals::scene},
};

constexpr boot_version_row::Layout boot_version_row_sites{
    .rows_start{0x534D5, {0xD9, 0xE8, 0xD9, 0x54, 0x24}},
    .print_colored{0xC9D80, {0x81, 0xEC, 0x0C, 0x02, 0x00}},
    .game_rows = 5,
};

constexpr release_screen::Layout release_screen_sites{
    .texts_start{0x556F6, {0x8B, 0x86, 0x8C, 0x00, 0x00}},
    .leave{0x55520, {0x8B, 0x17, 0x8B, 0x42, 0x2C}},
    .stay = 0x554E4,
    .print_colored{boot_version_row_sites.print_colored},
    .start_pressed = 0x1FFA0,
    .text_engine = 0x5DCC648,
};

constexpr light_patterns::Layout light_pattern_sites{{0xDEFE0, {0x83, 0xEC, 0x08, 0x55, 0x57}}, 0xDF02F};
constexpr pin_digits::Layout pin_digit_sites{
    .digit_entry{0x3DA6C, {0x8B, 0x6E, 0x0C, 0x83, 0xFD}},
    .digit_entry_done{0x3DBA7, {0x5F, 0x5D, 0x5B, 0xC3, 0xCC}},
    .all_digits_typed{0x3DBC0, {0x83, 0x78, 0x0C, 0x04, 0x1B}},
    .all_digits_typed_return = 0x3DBC7,
};

int frames_per_update()
{
    return g_full_rate ? frames_per_full_rate_update : frames_per_stock_update;
}

void install_frame_start_inputs()
{
    if (!input_hold::install(input_hold_sites, frame_loop::updates)) {
        game_log::write("fps: unknown build, menus read the controller on every update");
    }
    if (!pin_digits::install(pin_digit_sites, frame_loop::updates)) {
        game_log::write("fps: unknown build, the PIN screen sees a typed digit half a frame early");
    }
}

void install_afp_parts(HMODULE libafp)
{
    if (!frame_cues::install(libafp)) {
        game_log::write("fps: unknown libafp build, AFP frame cues can fire twice");
    }
    if (!afp_frame_writes::install(libafp) || !afp_layer_interp::install(libafp, frame_loop::updates)) {
        game_log::write("fps: unknown libafp build, AFP animations keep 60 fps poses");
    }
}

void install_song_screen_parts()
{
    if (!song_ticks::install()) {
        game_log::write("fps: unknown build, songs keep 1/60 s ticks");
    }
    if (!gameplay_rate::install()) {
        game_log::write("fps: unknown build, song screen timers not converted");
    }
    if (!laser_scroll::install()) {
        game_log::write("fps: unknown build, lasers move in whole pixels");
    }
    if (!lane_wobble::install()) {
        game_log::write("fps: unknown build, the lane tilt wobble can start half a frame early");
    }
    if (!stage_loading::install()) {
        game_log::write("fps: unknown build, the song loading screen can end half a frame early");
    }
    if (!song_end::install()) {
        game_log::write("fps: unknown build, the song end dim and fade switch half a frame early");
    }
    if (!song_frame_starts::install()) {
        game_log::write("fps: unknown build, the song can end half a frame early");
    }
    if (!hud_steps::install()) {
        game_log::write("fps: unknown build, song screen HUD steps can start half a frame early");
    }
}

void install_menu_parts()
{
    if (!menu_rate::install()) {
        game_log::write("fps: unknown build, network steps, sound fades and button repeats run twice as fast");
    }
    if (!menu_glides::install()) {
        game_log::write("fps: unknown build, menu lists glide twice as fast");
    }
    if (!light_patterns::install(light_pattern_sites, frame_loop::updates)) {
        game_log::write("fps: unknown build, the light patterns run twice as fast");
    }
    if (!once_per_frame::install()) {
        game_log::write("fps: unknown build, menu timers outside the screen states run twice as fast");
    }
    if (!status_reads::install()) {
        game_log::write("fps: unknown build, screens can see a credit or a network change half a frame early");
    }
    if (!package_download::install()) {
        game_log::write("fps: unknown build, the boot download screen runs its steps on every update");
    }
}

void install_full_rate_parts(HMODULE libafp)
{
    if (!state_frames::install() || !state_formulas::install() || !scene_base::install()) {
        game_log::write("fps: unknown build, screen state timers not converted");
    }
    install_frame_start_inputs();
    install_song_screen_parts();
    install_menu_parts();
    install_afp_parts(libafp);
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
    if (!knob_input::install(sites::knob_input, frames_per_update, input_hold::held)) {
        game_log::write("knobs: unknown build, knob handling not installed");
    }
    if (!hi_speed_limit::install()) {
        game_log::write("hi-speed: unknown build, hi-speed stays limited to 6.0");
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
        game_log::write("hud: unknown libafp build, FAST/SLOW not shown");
        return;
    }
    if (!hud_update::install()) {
        game_log::write("hud: unknown build, in-song FAST/SLOW not shown");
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
    if (!boot_version_row::install(boot_version_row_sites)) {
        game_log::write("boot: unknown build, version not shown on the boot screen");
    }
    if (!release_screen::install(release_screen_sites)) {
        game_log::write("updates: unknown build, new releases not shown on the update check screen");
    }
    if (config.audio_backend == AudioBackend::asio) {
        asio_device::install(config,
            {layout::globals::direct_sound_create8_import, layout::globals::amp_volume_import,
                layout::globals::sound_system});
    }
    if (config.fps) {
        install_frame_rate();
    }
    if (!song_previews::install()) {
        game_log::write("music select: unknown build, song previews load on the game's own thread");
    }
    if (!known_files::install()) {
        game_log::write("music select: unknown build, song files are looked up on the game thread");
    }
    if (!letter_pictures::install()) {
        game_log::write("text: unknown build, new letters are drawn on the game thread");
    }
    install_input();
    install_hud();
    if (config.sub_screen && !sub_screen::install(frames_per_update)) {
        game_log::write("sub screen: unknown build, not shown");
    }
}

}
