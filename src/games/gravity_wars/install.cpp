#include "games/gravity_wars/install.h"

#include "dilemma_version.h"
#include "features/afp_layer_interp.h"
#include "features/boot_version_row.h"
#include "features/knob_input.h"
#include "features/release_screen.h"
#include "games/gravity_wars/audio.h"
#include "games/gravity_wars/frame_loop.h"
#include "games/gravity_wars/hi_speed_limit.h"
#include "games/gravity_wars/lobby_jump.h"
#include "games/gravity_wars/play_offsets.h"
#include "games/gravity_wars/saved_offsets.h"
#include "games/gravity_wars/second_update.h"
#include "games/gravity_wars/sites.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <windows.h>

#include <cstdint>
#include <format>

namespace dilemma::gravity_wars {

namespace {

constexpr std::uintptr_t log_body_misc_import = 0x269840;
constexpr int frames_per_game_frame = 2;

constexpr boot_version_row::Layout boot_version_row_sites{
    .rows_start{0xB2E15, {0xD9, 0xE8, 0xD9, 0x54, 0x24}},
    .print_colored{0x1A2B90, {0x81, 0xEC, 0x0C, 0x02, 0x00}},
    .game_rows = 6,
};

constexpr release_screen::Layout release_screen_sites{
    .texts_start{0xB62E6, {0x8B, 0x86, 0x88, 0x00, 0x00}},
    .leave{0xB60F0, {0x8B, 0x17, 0x8B, 0x42, 0x2C}},
    .stay = 0xB60B4,
    .print_colored{boot_version_row_sites.print_colored},
    .start_pressed = 0x41AF0,
    .text_engine = 0x81AE870,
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
    if (!knob_input::install(sites::knob_input, frames_per_update)) {
        game_log::write("knobs: unknown build, knob handling not installed");
    }
    if (!hi_speed_limit::install()) {
        game_log::write("hi-speed: unknown build, hi-speed stays limited to 7.0");
    }
    if (!lobby_jump::install()) {
        game_log::write("lobbies: unknown build, BT-D does not jump to songs with a lobby");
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
}

}

void install(const Config& config)
{
    game_log::attach(log_body_misc_import);
    game_log::write(std::format("dilemma {}", version));
    if (!boot_version_row::install(boot_version_row_sites)) {
        game_log::write("boot: unknown build, version not shown on the boot screen");
    }
    if (config.release_check && !release_screen::install(release_screen_sites)) {
        game_log::write("updates: unknown build, new releases not shown on the update check screen");
    }
    if (config.audio_backend == AudioBackend::asio) {
        audio::install_asio(config);
    }
    install_offsets();
    install_input();
    if (config.fps) {
        install_frame_rate();
    }
}

}
