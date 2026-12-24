#include "features/sub_screen_link.h"

#include "features/keypad_taps.h"
#include "features/menu_countdown.h"
#include "features/pin_box.h"
#include "features/profile_settings.h"
#include "hook/game_log.h"
#include "hook/game_module.h"
#include "hook/stack_values.h"
#include "sub_screen/display.h"
#include "sub_screen/panel_files.h"
#include "sub_screen/panel_loader.h"
#include "sub_screen/request.h"
#include "sub_screen/session.h"

#include <cstdint>
#include <exception>
#include <filesystem>
#include <format>
#include <memory>
#include <optional>
#include <utility>
#include <variant>

namespace dilemma::sub_screen_link {

namespace {

using sub_screen::Cue;
using sub_screen::Scene;
using Sounds = system_sound::Layout;

constexpr int erase_key = 12;
constexpr std::uint64_t small_address_space = 0x8000'0000;
constexpr const char* game_graphics = "data/graphics";

Layout g_layout;
safetyhook::MidHook g_update_hook;
safetyhook::MidHook g_device_wanted_hook;
safetyhook::MidHook g_scene_drawn_hook;
safetyhook::MidHook g_present_hook;
FramesPerUpdate g_frames_per_update = nullptr;
std::shared_ptr<sub_screen::PanelLoader> g_loader;
std::unique_ptr<sub_screen::Session> g_session;
bool g_stopped = false;

int Sounds::* sound_of(Cue cue)
{
    switch (cue) {
    case Cue::key:
    case Cue::erase:
        return &Sounds::pin_digit;
    case Cue::pad_open:
    case Cue::page_open:
        return &Sounds::window_opens;
    case Cue::close:
        return &Sounds::window_closes;
    case Cue::choose:
    case Cue::slide:
        break;
    }
    return &Sounds::move;
}

void apply(const Layout& layout, Cue cue)
{
    if (cue != Cue::key || !pin_box::is_open()) {
        system_sound::play(layout.sounds, sound_of(cue));
    }
}

void apply(const Layout&, const sub_screen::PressKey& press)
{
    if (press.key == erase_key) {
        pin_box::erase_digit();
    } else {
        keypad_taps::tap(press.key);
    }
}

void apply(const Layout& layout, const sub_screen::Change& change)
{
    sub_screen_settings::apply(layout.settings, change);
}

void apply(const Layout& layout, const sub_screen::ChooseSong& choice)
{
    layout.jump_to_song(choice.id);
}

Scene shown_scene(GameScene scene)
{
    if (pin_box::is_open()) {
        return Scene::pin;
    }
    switch (scene) {
    case GameScene::title:
        return Scene::title;
    case GameScene::music_select:
        return Scene::music_select;
    case GameScene::song:
        return Scene::song;
    case GameScene::other:
    case GameScene::credit_over:
        break;
    }
    return Scene::waiting;
}

void follow_credit(GameScene scene)
{
    if (scene == GameScene::music_select || scene == GameScene::song) {
        profile_settings::start_credit();
    } else if (scene == GameScene::title || scene == GameScene::credit_over) {
        profile_settings::end_credit();
    }
}

sub_screen::GameState state_of(const Layout& layout, GameScene scene)
{
    return {.scene = shown_scene(scene),
        .seconds_left = menu_countdown::seconds_left(),
        .settings = sub_screen_settings::current(layout.settings),
        .songs = layout.song_choice()};
}

void stop(const std::exception& error)
{
    game_log::write(std::format("sub screen: stopped, {}", error.what()));
    g_stopped = true;
}

void apply(const Layout& layout, const sub_screen::Requests& requests)
{
    for (const sub_screen::Request& request : requests) {
        std::visit([&](const auto& asked) { apply(layout, asked); }, request);
    }
}

void update_panel(const Layout& layout, GameScene scene)
{
    if (!g_session || g_stopped) {
        return;
    }
    try {
        apply(layout, g_session->update(state_of(layout, scene), g_frames_per_update()));
    } catch (const std::exception& error) {
        stop(error);
    }
}

void on_game_update(safetyhook::Context&)
{
    const Layout& layout = g_layout;
    const GameScene scene = layout.scene();
    pin_box::count_update();
    menu_countdown::count_update();
    follow_credit(scene);
    update_panel(layout, scene);
}

void on_device_wanted(safetyhook::Context& ctx)
{
    const DisplaySites& sites = g_layout.display;
    sub_screen::share_next_device(
        sites.direct3d(ctx), read<sub_screen::CreateWindowFn>(game::address(sites.create_window_import)));
}

void on_scene_drawn(safetyhook::Context& ctx)
{
    if (g_stopped) {
        return;
    }
    try {
        IDirect3DDevice9* const device = g_layout.display.device(ctx);
        if (std::unique_ptr<sub_screen::Display> display = sub_screen::open_display(device)) {
            g_session = std::make_unique<sub_screen::Session>(device, std::move(display), g_loader);
        }
        if (g_session) {
            g_session->draw();
        }
    } catch (const std::exception& error) {
        stop(error);
    }
}

void on_present(safetyhook::Context& ctx)
{
    if (g_session) {
        g_session->present();
        game::continue_at(ctx, game::address(g_layout.display.after_present));
    }
}

bool address_space_is_large()
{
    MEMORYSTATUSEX memory{};
    memory.dwLength = sizeof(memory);
    if (GlobalMemoryStatusEx(&memory) != FALSE && memory.ullTotalVirtual <= small_address_space) {
        game_log::write("sub screen: not shown, this spice.exe gives the game only 2 GB of memory; use the one in "
                        "spice2x's extras/largeaddressaware folder");
        return false;
    }
    return true;
}

bool hook_display(const DisplaySites& sites)
{
    if (!game::matches(sites.device_wanted) || !game::matches(sites.scene_drawn) || !game::matches(sites.present)) {
        return false;
    }
    g_device_wanted_hook = game::mid_hook_at(sites.device_wanted, on_device_wanted);
    g_scene_drawn_hook = game::mid_hook_at(sites.scene_drawn, on_scene_drawn);
    g_present_hook = game::mid_hook_at(sites.present, on_present);
    return g_device_wanted_hook && g_scene_drawn_hook && g_present_hook;
}

bool start_panel(const Layout& layout)
{
    const std::optional<std::filesystem::path> graphics
        = sub_screen::find_panel_graphics(std::filesystem::current_path());
    if (!graphics) {
        game_log::write("sub screen: not shown, no SOUND VOLTEX NABLA folder next to this game's folder");
        return true;
    }
    if (!address_space_is_large()) {
        return true;
    }
    if (!hook_display(layout.display)) {
        return false;
    }
    const GamePictures& pictures = layout.pictures;
    g_loader = sub_screen::start_loading({.graphics = *graphics,
        .panel_tint = pictures.panel_tint,
        .images = pictures.files(game_graphics),
        .dress_and_list_songs = [dress = pictures.dress_and_list_songs, nabla_data = graphics->parent_path()](
                                    sub_screen::AssetLibrary& assets) { return dress(assets, nabla_data); }});
    return true;
}

}

bool install(const Layout& layout, FramesPerUpdate frames_per_update)
{
    g_layout = layout;
    g_frames_per_update = frames_per_update;
    g_update_hook = game::mid_hook_at(layout.game_update, on_game_update);
    return g_update_hook && start_panel(layout);
}

}
