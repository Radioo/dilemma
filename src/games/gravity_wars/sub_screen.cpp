#include "games/gravity_wars/sub_screen.h"

#include "features/keypad_taps.h"
#include "features/pin_box.h"
#include "features/sub_screen_link.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/headphones.h"
#include "games/gravity_wars/judgement_display.h"
#include "games/gravity_wars/lane_speed.h"
#include "games/gravity_wars/menu_countdown.h"
#include "games/gravity_wars/player_params.h"
#include "games/gravity_wars/scene_ids.h"
#include "games/gravity_wars/song_catalog.h"
#include "games/gravity_wars/song_wheel.h"
#include "games/gravity_wars/sub_screen_art.h"
#include "games/gravity_wars/system_sounds.h"
#include "hook/game_module.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <initializer_list>

namespace dilemma::gravity_wars::sub_screen {

namespace {

using sub_screen_link::GameScene;

constexpr PerEdition<CodeSite> pin_box_update{
    .gravity_wars{0x8D5C2, {0x0F, 0x83, 0x3C, 0x01, 0x00}},
    .heavenly_haven{0x8F382, {0x0F, 0x83, 0x3C, 0x01, 0x00}},
};
constexpr PerEdition<std::uintptr_t> keypad_status_import{.gravity_wars = 0x269644, .heavenly_haven = 0x2D2640};
constexpr PerEdition<CodeSite> game_update{
    .gravity_wars{0x1D0D, {0x80, 0x7D, 0x0C, 0x00, 0x0F}},
    .heavenly_haven{0x2325, {0x80, 0x7B, 0x0C, 0x00, 0x0F}},
};
constexpr PerEdition<sub_screen_link::DisplaySites> display_sites{
    .gravity_wars{.device_wanted{0x1476, {0xA1, 0x78, 0x63, 0x31, 0x10}},
        .direct3d = sub_screen_link::held_in_global<IDirect3D9*, 0x316378>,
        .create_window_import = 0x26931C,
        .scene_drawn{0x1FCC, {0xA1, 0x7C, 0x63, 0x31, 0x10}},
        .device = sub_screen_link::held_in_global<IDirect3DDevice9*, 0x31637C>,
        .present{0x207F, {0x6A, 0x00, 0x6A, 0x00, 0x6A}},
        .after_present = 0x208A},
    .heavenly_haven{.device_wanted{0x1863, {0xA1, 0x08, 0x1C, 0x3A, 0x10}},
        .direct3d = sub_screen_link::held_in_global<IDirect3D9*, 0x3A1C08>,
        .create_window_import = 0x2D2344,
        .scene_drawn{0x2759, {0xA1, 0x0C, 0x1C, 0x3A, 0x10}},
        .device = sub_screen_link::held_in_global<IDirect3DDevice9*, 0x3A1C0C>,
        .present{0x2809, {0x6A, 0x00, 0x6A, 0x00, 0x6A}},
        .after_present = 0x2814},
};
constexpr PerEdition<int> loudest_headphones{.gravity_wars = 7, .heavenly_haven = 9};
constexpr PerEdition<dilemma::sub_screen::SheetTint> panel_tint{
    .gravity_wars = dilemma::sub_screen::SheetTint::gold, .heavenly_haven = dilemma::sub_screen::SheetTint::blue};
constexpr const char* game_songs = "data/others/music_db.xml";

GameScene scene()
{
    const std::int32_t current = scene_id::current->get();
    const scene_id::Scenes& scenes = *scene_id::scenes;
    const auto is_one_of = [&](std::initializer_list<std::int32_t> ids) { return std::ranges::contains(ids, current); };
    if (is_one_of({scenes.title, scenes.title_warning, scenes.title_movie, scenes.demo_play, scenes.demo_tutorial})) {
        return GameScene::title;
    }
    if (is_one_of({scenes.song, scenes.result, scenes.total_result})) {
        return GameScene::song;
    }
    if (current == scenes.card_out) {
        return GameScene::credit_over;
    }
    return current == scenes.music_select ? GameScene::music_select : GameScene::other;
}

dilemma::sub_screen::Songs dress_and_list_songs(dilemma::sub_screen::AssetLibrary& assets, const std::filesystem::path&)
{
    sub_screen_art::dress(assets);
    return song_catalog::read(game_songs, assets);
}

sub_screen_link::Layout link_layout()
{
    return {.display = *display_sites,
        .game_update = *game_update,
        .scene = scene,
        .sounds{*system_sounds},
        .settings{.headphones_plugged_in = headphones::plugged_in,
            .headphone_level = headphones::level,
            .loudest_headphones = *loudest_headphones,
            .set_headphone_level = headphones::set_level,
            .lane_speed_tenths{.get = lane_speed::tenths, .set = lane_speed::set_tenths},
            .judgement_place{.get = judgement_display::place_choice, .set = judgement_display::choose_place}},
        .jump_to_song = song_wheel::jump_to_song,
        .song_choice = song_wheel::song_choice,
        .pictures{.panel_tint = *panel_tint,
            .files = sub_screen_art::image_files,
            .dress_and_list_songs = dress_and_list_songs}};
}

}

bool install(sub_screen_link::FramesPerUpdate frames_per_update)
{
    if (!headphones::matches_build() || !player_params::matches_build() || !pin_box::install(*pin_box_update)
        || !menu_countdown::install() || !song_wheel::install()) {
        return false;
    }
    keypad_taps::install(*keypad_status_import);
    return sub_screen_link::install(link_layout(), frames_per_update);
}

}
