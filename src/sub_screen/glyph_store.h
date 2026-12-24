#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/glyph_painter.h"
#include "sub_screen/text.h"

#include <array>
#include <map>
#include <string>
#include <utility>

namespace dilemma::sub_screen {

using GlyphPainters = std::array<GlyphPainter, face_count>;

class GlyphStore final : public TextSource {
public:
    GlyphStore(AssetLibrary& assets, GlyphPainters painters) : m_assets(&assets), m_painters(std::move(painters)) {}

    [[nodiscard]] Text text(const TextStyle& style, const std::wstring& words) override;

private:
    [[nodiscard]] const Glyph& glyph(const TextStyle& style, wchar_t letter);

    AssetLibrary* m_assets;
    GlyphPainters m_painters;
    std::map<std::pair<TextStyle, wchar_t>, Glyph> m_glyphs;
};

}
