#include "games/gravity_wars/install.h"

#include "dilemma_version.h"
#include "features/afp_layer_interp.h"
#include "features/boot_version_row.h"
#include "features/knob_input.h"
#include "features/light_patterns.h"
#include "features/release_screen.h"
#include "games/gravity_wars/audio.h"
#include "games/gravity_wars/frame_loop.h"
#include "games/gravity_wars/hi_speed_limit.h"
#include "games/gravity_wars/judgement_display.h"
#include "games/gravity_wars/known_files.h"
#include "games/gravity_wars/letter_pictures.h"
#include "games/gravity_wars/lobby_jump.h"
#include "games/gravity_wars/package_waits.h"
#include "games/gravity_wars/play_offsets.h"
#include "games/gravity_wars/saved_offsets.h"
#include "games/gravity_wars/second_update.h"
#include "games/gravity_wars/sites.h"
#include "games/gravity_wars/song_previews.h"
#include "games/gravity_wars/sub_screen.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <windows.h>

#include <cstdint>
#include <format>

namespace dilemma::gravity_wars {

namespace {

constexpr PerEdition<std::uintptr_t> log_body_misc_import{.gravity_wars = 0x269840, .heavenly_haven = 0x2D2854};
constexpr int frames_per_game_frame = 2;
constexpr int frames_per_full_rate_update = 1;

constexpr PerEdition<CodeSite> print_colored{
    .gravity_wars{0x1A2B90, {0x81, 0xEC, 0x0C, 0x02, 0x00}},
    .heavenly_haven{0x1E4C30, {0x81, 0xEC, 0x0C, 0x02, 0x00}},
};

constexpr PerEdition<boot_version_row::Layout> boot_version_row_sites{
    .gravity_wars{
        .rows_start{0xB2E15, {0xD9, 0xE8, 0xD9, 0x54, 0x24}},
        .print_colored{print_colored.gravity_wars},
        .game_rows = 6,
    },
    .heavenly_haven{
        .rows_start{0xC50B5, {0xD9, 0xE8, 0xD9, 0x54, 0x24}},
        .print_colored{print_colored.heavenly_haven},
        .game_rows = 6,
    },
};

constexpr PerEdition<release_screen::Layout> release_screen_sites{
    .gravity_wars{
        .texts_start{0xB62E6, {0x8B, 0x86, 0x88, 0x00, 0x00}},
        .leave{0xB60F0, {0x8B, 0x17, 0x8B, 0x42, 0x2C}},
        .stay = 0xB60B4,
        .print_colored{print_colored.gravity_wars},
        .start_pressed = 0x41AF0,
        .text_engine = 0x81AE870,
    },
    .heavenly_haven{
        .texts_start{0xC8926, {0x8B, 0x86, 0x8C, 0x00, 0x00}},
        .leave{0xC8732, {0x8B, 0x17, 0x8B, 0x42, 0x2C}},
        .stay = 0xC86F6,
        .print_colored{print_colored.heavenly_haven},
        .start_pressed = 0x46A90,
        .text_engine = 0x81EF6D0,
    },
};

constexpr PerEdition<light_patterns::Layout> light_pattern_sites{
    .gravity_wars{{0x1C6D30, {0x83, 0xEC, 0x20, 0x56, 0x57}}, 0x1C6D92},
    .heavenly_haven{{0x20C8B0, {0x83, 0xEC, 0x20, 0x53, 0x55}}, 0x20C912},
};

void install_frame_rate()
{
    const HMODULE libafp = game::wait_for_module("libafp-win32.dll");
    if (!frame_loop::install(libafp)) {
        game_log::write("fps: unknown build, frame rate patch not installed");
        return;
    }
    if (!second_update::install(libafp)) {
        game_log::write("fps: song and menu code not matched, songs and menus keep 60 fps motion");
    }
    if (!light_patterns::install(*light_pattern_sites, frame_loop::updates)) {
        game_log::write("lights: unknown build, light patterns run twice as fast on some screens");
    }
    if (!afp_layer_interp::install(libafp, frame_loop::updates)) {
        game_log::write("fps: unknown libafp build, AFP animations keep 60 fps poses");
    }
}

int frames_per_update()
{
    return frames_per_game_frame;
}

void install_input()
{
    if (!knob_input::install(*sites::knob_input, frames_per_update, knob_input::never_held)) {
        game_log::write("knobs: unknown build, knob handling not installed");
    }
    if (!hi_speed_limit::install()) {
        game_log::write("hi-speed: unknown build, hi-speed stays limited to 7.0");
    }
    if (!lobby_jump::install()) {
        game_log::write("lobbies: unknown build, BT-D does not jump to songs with a lobby");
    }
}

void install_music_select()
{
    if (!song_previews::install()) {
        game_log::write("music select: unknown build, song previews load on the game's own thread");
    }
    if (!known_files::install()) {
        game_log::write("music select: unknown build, song files are looked up on the game thread");
    }
    if (!package_waits::install()) {
        game_log::write("music select: unknown build, the game waits up to 20 ms for each package");
    }
}

void install_offsets()
{
    if (!play_offsets::install()) {
        game_log::write("offsets: unknown build, audio and video offsets not installed");
        return;
    }
    if (!saved_offsets::install()) {
        game_log::write("offsets: unknown build, audio and video offsets are not saved on the server");
    }
    if (!judgement_display::install()) {
        game_log::write("early/late: unknown build, the display keeps the game's own choices");
    }
}

int panel_frames_per_update()
{
    return frame_loop::updates() != 0 ? frames_per_full_rate_update : frames_per_game_frame;
}

void install_sub_screen()
{
    if (!sub_screen::install(panel_frames_per_update)) {
        game_log::write("sub screen: unknown build, not shown");
    }
}

}

void install(Edition edition, const Config& config)
{
    run_on(edition);
    game_log::attach(*log_body_misc_import);
    game_log::write(std::format("dilemma {}", version));
    if (!boot_version_row::install(*boot_version_row_sites)) {
        game_log::write("boot: unknown build, version not shown on the boot screen");
    }
    if (!release_screen::install(*release_screen_sites)) {
        game_log::write("updates: unknown build, new releases not shown on the update check screen");
    }
    if (config.audio_backend == AudioBackend::asio) {
        audio::install_asio(config);
    }
    install_music_select();
    if (!letter_pictures::install()) {
        game_log::write("text: unknown build, new letters are drawn on the game thread");
    }
    install_offsets();
    install_input();
    if (config.fps) {
        install_frame_rate();
    }
    if (config.sub_screen) {
        install_sub_screen();
    }
}

}
