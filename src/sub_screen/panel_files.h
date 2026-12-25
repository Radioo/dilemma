#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/glyph_store.h"
#include "sub_screen/letter_atlas.h"

#include <filesystem>

namespace dilemma::sub_screen {

void add_panel_files(AssetLibrary& assets);
[[nodiscard]] GlyphPainters panel_fonts(const std::filesystem::path& game_graphics);
[[nodiscard]] GlyphPainter word_font();
[[nodiscard]] LetterAtlas panel_letters();

}
