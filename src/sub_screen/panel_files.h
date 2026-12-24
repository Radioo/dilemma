#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/glyph_store.h"
#include "sub_screen/letter_atlas.h"

#include <filesystem>
#include <optional>

namespace dilemma::sub_screen {

[[nodiscard]] std::optional<std::filesystem::path> find_panel_graphics(const std::filesystem::path& game_folder);
void add_panel_files(AssetLibrary& assets, const std::filesystem::path& graphics);
[[nodiscard]] GlyphPainters panel_fonts(const std::filesystem::path& graphics);
[[nodiscard]] LetterAtlas panel_letters(const std::filesystem::path& graphics);

}
