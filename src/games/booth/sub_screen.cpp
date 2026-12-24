#include "games/booth/sub_screen.h"

#include "features/fast_slow_options.h"
#include "features/keypad_taps.h"
#include "features/lane_speed_choice.h"
#include "features/pin_box.h"
#include "features/sub_screen_link.h"
#include "games/booth/audio.h"
#include "games/booth/game_layout.h"
#include "games/booth/headphones.h"
#include "games/booth/menu_countdown.h"
#include "games/booth/song_catalog.h"
#include "games/booth/song_wheel.h"
#include "games/booth/sub_screen_art.h"
#include "games/booth/system_sounds.h"
#include "hook/game_module.h"

#include <cstdint>
#include <filesystem>

namespace dilemma::booth::sub_screen {

namespace {

using sub_screen_link::GameScene;

constexpr CodeSite pin_box_update{0x3D092, {0x0F, 0x83, 0x2F, 0x01, 0x00}};
constexpr std::uintptr_t keypad_status_import = 0xC2464;
constexpr const char* game_songs = "data/others/music_db/music_db.xml";

namespace scene_id {
constexpr std::int32_t game_over = 9;
constexpr std::int32_t title = 15;
constexpr std::int32_t title_warning = 16;
constexpr std::int32_t result = 17;
constexpr std::int32_t music_select = 26;
constexpr std::int32_t song = 27;
constexpr std::int32_t demo_play = 28;
constexpr std::int32_t demo_movie = 29;
constexpr std::int32_t card_out = 41;
}

constexpr lane_speed_choice::Layout lane_speed_sites{
    .pad_read{0x57179, {0x8B, 0x45, 0x14, 0x8B, 0x40}},
    .speed_pad{0x14},
    .scene{layout::globals::scene},
    .song_scene = scene_id::song,
    .song_speed{layout::globals::game_work + layout::game_work::hi_speed.offset},
    .profile_speeds{game::Global<std::uint8_t>{0x54987A7}, game::Global<std::uint8_t>{0x5498BB7}},
};

GameScene scene()
{
    switch (layout::globals::scene.get()) {
    case scene_id::title:
    case scene_id::title_warning:
    case scene_id::demo_play:
    case scene_id::demo_movie:
        return GameScene::title;
    case scene_id::game_over:
    case scene_id::card_out:
        return GameScene::credit_over;
    case scene_id::music_select:
        return GameScene::music_select;
    case scene_id::song:
    case scene_id::result:
        return GameScene::song;
    default:
        return GameScene::other;
    }
}

dilemma::sub_screen::Songs dress_and_list_songs(
    dilemma::sub_screen::AssetLibrary& assets, const std::filesystem::path& nabla_data)
{
    sub_screen_art::dress(assets);
    return song_catalog::read({.game = game_songs, .names = nabla_data / "others/music_db.xml"}, assets);
}

constexpr sub_screen_link::Layout link_sites{
    .display{.device_wanted{0x13A6, {0xA1, 0xE8, 0x83, 0x10, 0x10}},
        .direct3d = sub_screen_link::held_in_global<IDirect3D9*, 0x1083E8>,
        .create_window_import = 0xC2274,
        .scene_drawn{0x1E71, {0xA1, 0xEC, 0x83, 0x10, 0x10}},
        .device = sub_screen_link::held_in_global<IDirect3DDevice9*, 0x1083EC>,
        .present{0x1EFA, {0x6A, 0x00, 0x6A, 0x00, 0x6A}},
        .after_present = 0x1F05},
    .game_update{0x1D60, {0x51, 0x57, 0xE8, 0x99, 0xA8}},
    .scene = scene,
    .sounds{system_sounds},
    .settings{.headphones_plugged_in = headphones::plugged_in,
        .headphone_level = headphones::level,
        .loudest_headphones = 7,
        .set_headphone_level = headphones::set_level,
        .offsets = sub_screen_settings::own_offsets(audio::song_locked),
        .lane_speed_tenths{.get = lane_speed_choice::tenths, .set = lane_speed_choice::set_tenths},
        .judgement_place{.get = fast_slow_options::place_choice, .set = fast_slow_options::choose_place}},
    .jump_to_song = song_wheel::jump_to_song,
    .song_choice = song_wheel::song_choice,
    .pictures{.panel_tint = dilemma::sub_screen::SheetTint::blue,
        .files = sub_screen_art::image_files,
        .dress_and_list_songs = dress_and_list_songs},
};

}

bool install(sub_screen_link::FramesPerUpdate frames_per_update)
{
    if (!pin_box::install(pin_box_update) || !menu_countdown::install() || !headphones::install()
        || !lane_speed_choice::install(lane_speed_sites) || !song_wheel::install()) {
        return false;
    }
    keypad_taps::install(keypad_status_import);
    return sub_screen_link::install(link_sites, frames_per_update);
}

}
