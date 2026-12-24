#pragma once

#include "core/memory.h"
#include "features/sub_screen_settings.h"
#include "features/system_sound.h"
#include "hook/game_module.h"
#include "sub_screen/image_file.h"
#include "sub_screen/search_page.h"

#include <safetyhook.hpp>

#include <windows.h>

#include <d3d9.h>

#include <cstddef>
#include <cstdint>
#include <filesystem>

namespace dilemma::sub_screen_link {

enum class GameScene {
    other,
    title,
    credit_over,
    music_select,
    song
};

struct GamePictures {
    sub_screen::SheetTint panel_tint = sub_screen::SheetTint::none;
    sub_screen::ImageFiles (*files)(const std::filesystem::path& game_graphics) = nullptr;
    sub_screen::Songs (*dress_and_list_songs)(sub_screen::AssetLibrary& assets, const std::filesystem::path& nabla_data)
        = nullptr;
};

template <typename T, std::uintptr_t Rva> T held_in_global(const safetyhook::Context&)
{
    return game::Global<T>{Rva}.get();
}

struct DisplaySites {
    CodeSite device_wanted{};
    IDirect3D9* (*direct3d)(const safetyhook::Context& ctx) = nullptr;
    std::uintptr_t create_window_import = 0;
    CodeSite scene_drawn{};
    IDirect3DDevice9* (*device)(const safetyhook::Context& ctx) = nullptr;
    CodeSite present{};
    std::uintptr_t after_present = 0;
};

struct Layout {
    DisplaySites display;
    CodeSite game_update{};
    GameScene (*scene)() = nullptr;
    system_sound::Layout sounds;
    sub_screen_settings::GameSettings settings{};
    void (*jump_to_song)(std::size_t song) = nullptr;
    const sub_screen::SongChoice& (*song_choice)() = nullptr;
    GamePictures pictures;
};

using FramesPerUpdate = int (*)();

bool install(const Layout& layout, FramesPerUpdate frames_per_update);

}
