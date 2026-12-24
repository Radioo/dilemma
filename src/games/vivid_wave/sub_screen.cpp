#include "games/vivid_wave/sub_screen.h"

#include "core/memory.h"
#include "features/keypad_taps.h"
#include "features/pin_box.h"
#include "games/vivid_wave/headphones.h"
#include "games/vivid_wave/judgement_display.h"
#include "games/vivid_wave/lane_speed.h"
#include "games/vivid_wave/menu_countdown.h"
#include "games/vivid_wave/scene_ids.h"
#include "games/vivid_wave/song_catalog.h"
#include "games/vivid_wave/song_play.h"
#include "games/vivid_wave/song_wheel.h"
#include "games/vivid_wave/sub_screen_art.h"
#include "games/vivid_wave/system_sounds.h"
#include "games/vivid_wave/timing_offsets.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>

namespace dilemma::vivid_wave::sub_screen {

namespace {

using sub_screen_link::GameScene;

constexpr CodeSite pin_box_update{0x392A2, {0x44, 0x8B, 0x51, 0x0C, 0x41}};
constexpr std::uintptr_t keypad_status_import = 0x67C418;
constexpr const char* game_songs = "data/others/music_db.xml";

namespace game_app {
constexpr Field<IDirect3D9*> direct3d{0x70};
constexpr Field<IDirect3DDevice9*> device{0x78};
}

GameScene scene()
{
    const std::int32_t current = scene_id::current.get();
    if (std::ranges::contains(scene_id::title_scenes, current)) {
        return GameScene::title;
    }
    if (std::ranges::contains(scene_id::song_scenes, current)) {
        return GameScene::song;
    }
    if (std::ranges::contains(scene_id::credit_over_scenes, current)) {
        return GameScene::credit_over;
    }
    return current == scene_id::music_select ? GameScene::music_select : GameScene::other;
}

IDirect3D9* direct3d(const safetyhook::Context& ctx)
{
    return game_app::direct3d.get(ctx.r14);
}

IDirect3DDevice9* device(const safetyhook::Context& ctx)
{
    return game_app::device.get(ctx.rdi);
}

dilemma::sub_screen::Songs dress_and_list_songs(dilemma::sub_screen::AssetLibrary& assets, const std::filesystem::path&)
{
    sub_screen_art::dress(assets);
    return song_catalog::read(game_songs, assets);
}

constexpr sub_screen_link::Layout link_sites{
    .display{.device_wanted{0x5C59B5, {0x4C, 0x89, 0x64, 0x24, 0x58}},
        .direct3d = direct3d,
        .create_window_import = 0x67B860,
        .scene_drawn{0x5C49EF, {0x48, 0x8B, 0x4F, 0x78, 0x48}},
        .device = device,
        .present{0x5C4A9D, {0x48, 0x89, 0x74, 0x24, 0x20}},
        .after_present = 0x5C4ADC},
    .game_update{0x5C61E8, {0x45, 0x38, 0x7E, 0x18, 0x0F}},
    .scene = scene,
    .sounds{system_sounds},
    .settings{.headphones_plugged_in = headphones::plugged_in,
        .headphone_level = headphones::level,
        .loudest_headphones = 10,
        .set_headphone_level = headphones::set_level,
        .offsets{.sound{.get = timing_offsets::sound, .set = timing_offsets::set_sound},
            .picture{.get = timing_offsets::picture, .set = timing_offsets::set_picture},
            .limit = timing_offsets::limit,
            .unit = dilemma::sub_screen::OffsetUnit::step,
            .sound_works = timing_offsets::sound_works},
        .lane_speed_tenths{.get = lane_speed::tenths, .set = lane_speed::set_tenths},
        .judgement_place{.get = judgement_display::place_choice, .set = judgement_display::choose_place}},
    .jump_to_song = song_wheel::jump_to_song,
    .song_choice = song_wheel::song_choice,
    .pictures{.panel_tint = dilemma::sub_screen::SheetTint::pink,
        .files = sub_screen_art::image_files,
        .dress_and_list_songs = dress_and_list_songs},
};

}

bool install(sub_screen_link::FramesPerUpdate frames_per_update)
{
    if (!headphones::matches_build() || !timing_offsets::matches_build() || !song_play::install()
        || !pin_box::install(pin_box_update) || !menu_countdown::install() || !song_wheel::install()) {
        return false;
    }
    keypad_taps::install(keypad_status_import);
    return sub_screen_link::install(link_sites, frames_per_update);
}

}
