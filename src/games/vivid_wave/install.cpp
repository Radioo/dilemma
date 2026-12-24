#include "games/vivid_wave/install.h"

#include "dilemma_version.h"
#include "features/afp_frame_writes.h"
#include "features/afp_layer_interp.h"
#include "features/boot_version_row.h"
#include "features/knob_input.h"
#include "features/release_screen.h"
#include "games/vivid_wave/audio.h"
#include "games/vivid_wave/frame_loop.h"
#include "games/vivid_wave/hi_speed_limit.h"
#include "games/vivid_wave/judgement_display.h"
#include "games/vivid_wave/known_song_files.h"
#include "games/vivid_wave/letter_pictures.h"
#include "games/vivid_wave/lobby_jump.h"
#include "games/vivid_wave/saved_settings.h"
#include "games/vivid_wave/second_update.h"
#include "games/vivid_wave/song_previews.h"
#include "games/vivid_wave/sub_screen.h"
#include "games/vivid_wave/text_atlas.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <windows.h>

#include <cstdint>
#include <format>

namespace dilemma::vivid_wave {

namespace {

constexpr std::uintptr_t log_body_misc_import = 0x67BD68;
constexpr CodeSite print_colored{0x604BA0, {0x4C, 0x89, 0x4C, 0x24, 0x20}};
constexpr boot_version_row::Layout boot_version_row_sites{
    .rows_start{0x4EB11A, {0x0F, 0x28, 0x05, 0x5F, 0xD0}},
    .print_colored{print_colored},
    .game_rows = 7,
    .row_height = 24,
};

constexpr release_screen::Layout release_screen_sites{
    .texts_start{0x55F44B, {0x48, 0x8B, 0x97, 0xD0, 0x00}},
    .leave{0x55F90B, {0x33, 0xD2, 0x48, 0x8B, 0xCB}},
    .stay = 0x55F933,
    .print_colored{print_colored},
    .start_pressed = 0x40DA20,
    .text_engine = 0xE108C0,
    .area{.right_x = 1048, .bottom_y = 1780},
    .footer_y = 1820,
};

constexpr int frames_per_game_frame = 2;
constexpr int frames_per_full_rate_update = 1;
constexpr knob_input::Sites knob_input_sites{
    .poll_slot{0x739BF0, 0x617760},
    .knob_delta{0x619080, {0x48, 0x83, 0xEC, 0x28, 0x83}},
    .knob_delta_quarter{0x619040, {0x48, 0x83, 0xEC, 0x28, 0xE8}},
    .tick_vol_update_slot{0x701EF8, 0x5408B0},
    .knobs_now{0x48},
    .knobs_before{0x50},
};

int frames_per_update()
{
    return frames_per_game_frame;
}

void install_input()
{
    if (!knob_input::install(knob_input_sites, frames_per_update, knob_input::never_held)) {
        game_log::write("knobs: unknown build, knob handling not installed");
    }
    if (!hi_speed_limit::install()) {
        game_log::write("hi-speed: unknown build, hi-speed stays limited to 8.0");
    }
    if (!lobby_jump::install()) {
        game_log::write("lobbies: unknown build, BT-D does not jump to lobbies");
    }
}

void install_background_loading()
{
    if (!known_song_files::install() || !song_previews::install()) {
        game_log::write("music select: unknown build, songs load on the game thread");
    }
    if (!letter_pictures::install() || !text_atlas::install()) {
        game_log::write("text: unknown build, new letters are drawn on the game thread");
    }
}

void install_frame_rate()
{
    if (!frame_loop::install()) {
        game_log::write("fps: unknown build, frame rate patch not installed");
        return;
    }
    const HMODULE afp_core = game::wait_for_module("afp-core.dll");
    if (!afp_frame_writes::install(afp_core) || !afp_layer_interp::install(afp_core, frame_loop::updates)) {
        game_log::write("fps: unknown afp-core build, AFP animations keep 60 fps poses");
    }
    if (!second_update::install(afp_core)) {
        game_log::write("fps: song and menu code not matched, songs and menus keep 60 fps motion");
    }
}

void install_judgement_display()
{
    if (!judgement_display::install()) {
        game_log::write("early/late: unknown build, the display keeps the game's own choices");
    }
    if (!saved_settings::install()) {
        game_log::write("early/late: unknown build, the display's choices are not saved on the server");
    }
}

int panel_frames_per_update()
{
    return frame_loop::updates() != 0 ? frames_per_full_rate_update : frames_per_game_frame;
}

}

void install(const Config& config)
{
    game_log::attach(log_body_misc_import);
    game_log::write(std::format("dilemma {}", version));
    if (!boot_version_row::install(boot_version_row_sites)) {
        game_log::write("boot: unknown build, version not shown on the boot screen");
    }
    if (!release_screen::install(release_screen_sites)) {
        game_log::write("updates: unknown build, new releases not shown on the update check screen");
    }
    if (config.audio_backend == AudioBackend::asio && !audio::install_asio(config)) {
        game_log::write("audio: unknown build, ASIO output not installed");
    }
    install_input();
    install_background_loading();
    install_judgement_display();
    if (config.fps) {
        install_frame_rate();
    }
    if (config.sub_screen && !sub_screen::install(panel_frames_per_update)) {
        game_log::write("sub screen: unknown build, not shown");
    }
}

}
