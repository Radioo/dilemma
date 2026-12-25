#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/glyph_store.h"
#include "sub_screen/image_file.h"
#include "sub_screen/quad_renderer.h"
#include "sub_screen/request.h"
#include "sub_screen/song.h"
#include "sub_screen/sub_screen.h"

#include <windows.h>

#include <d3d9.h>

#include <filesystem>
#include <functional>

namespace dilemma::sub_screen {

struct Plan {
    std::filesystem::path game_graphics;
    SheetTint panel_tint = SheetTint::none;
    ImageFiles images;
    std::function<Songs(AssetLibrary&)> dress_and_list_songs;
};

class Panel {
public:
    Panel(const Plan& plan, AssetLibrary assets);

    void update(const GameState& state, Contacts contacts, Requests& requests);
    void draw(QuadRenderer& renderer, IDirect3DSurface9* target);

private:
    AssetLibrary m_assets;
    GlyphStore m_glyphs;
    SubScreen m_screen;
};

}
