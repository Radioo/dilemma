#include "games/infinite_infection/sub_screen.h"

#include "features/fast_slow_options.h"
#include "features/keypad_taps.h"
#include "features/lane_speed_choice.h"
#include "features/pin_box.h"
#include "features/sub_screen_link.h"
#include "games/infinite_infection/game_layout.h"
#include "games/infinite_infection/headphones.h"
#include "games/infinite_infection/menu_countdown.h"
#include "games/infinite_infection/scene_ids.h"
#include "games/infinite_infection/song_catalog.h"
#include "games/infinite_infection/song_wheel.h"
#include "games/infinite_infection/sub_screen_art.h"
#include "games/infinite_infection/system_sounds.h"
#include "hook/game_module.h"

#include <cstdint>
#include <filesystem>

namespace dilemma::infinite_infection::sub_screen {

namespace {

using sub_screen_link::GameScene;

constexpr CodeSite pin_box_update{0x3DA72, {0x0F, 0x83, 0x2F, 0x01, 0x00}};
constexpr std::uintptr_t keypad_status_import = 0x12F548;
constexpr std::uintptr_t song_speed_in_work = 0xE8;
constexpr const char* game_songs = "data/others/music_db.xml";

constexpr lane_speed_choice::Layout lane_speed_sites{
    .pad_read{0x8D095, {0x8B, 0x45, 0x48, 0x8B, 0x40}},
    .speed_pad{0x48},
    .scene{layout::globals::scene},
    .song_scene = scene_id::song,
    .song_speed{layout::globals::game_work + song_speed_in_work},
    .profile_speeds{game::Global<std::uint8_t>{0x5D79885}, game::Global<std::uint8_t>{0x5D7991D}},
};

GameScene scene()
{
    switch (layout::globals::scene.get()) {
    case scene_id::title:
    case scene_id::title_warning:
    case scene_id::demo_play:
    case scene_id::demo_movie:
        return GameScene::title;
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

dilemma::sub_screen::Songs dress_and_list_songs(dilemma::sub_screen::AssetLibrary& assets, const std::filesystem::path&)
{
    sub_screen_art::dress(assets);
    return song_catalog::read(game_songs, assets);
}

constexpr sub_screen_link::Layout link_sites{
    .display{.device_wanted{0x13E6, {0xA1, 0x18, 0x81, 0x18, 0x10}},
        .direct3d = sub_screen_link::held_in_global<IDirect3D9*, 0x188118>,
        .create_window_import = 0x12F2A0,
        .scene_drawn{0x1E7C, {0xA1, 0x1C, 0x81, 0x18, 0x10}},
        .device = sub_screen_link::held_in_global<IDirect3DDevice9*, 0x18811C>,
        .present{0x1F2F, {0x6A, 0x00, 0x6A, 0x00, 0x6A}},
        .after_present = 0x1F3A},
    .game_update{0x1BC9, {0xE8, 0x02, 0x75, 0x0A, 0x00}},
    .scene = scene,
    .sounds{system_sounds},
    .settings{.headphones_plugged_in = headphones::plugged_in,
        .headphone_level = headphones::level,
        .loudest_headphones = 7,
        .set_headphone_level = headphones::set_level,
        .lane_speed_tenths{.get = lane_speed_choice::tenths, .set = lane_speed_choice::set_tenths},
        .judgement_place{.get = fast_slow_options::place_choice, .set = fast_slow_options::choose_place}},
    .jump_to_song = song_wheel::jump_to_song,
    .song_choice = song_wheel::song_choice,
    .pictures{.panel_tint = dilemma::sub_screen::SheetTint::magenta,
        .files = sub_screen_art::image_files,
        .dress_and_list_songs = dress_and_list_songs},
};

}

bool install(sub_screen_link::FramesPerUpdate frames_per_update)
{
    if (!headphones::matches_build() || !pin_box::install(pin_box_update) || !menu_countdown::install()
        || !lane_speed_choice::install(lane_speed_sites) || !song_wheel::install()) {
        return false;
    }
    keypad_taps::install(keypad_status_import);
    return sub_screen_link::install(link_sites, frames_per_update);
}

}
