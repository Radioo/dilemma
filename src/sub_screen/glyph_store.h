#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/glyph_painter.h"
#include "sub_screen/letter_atlas.h"
#include "sub_screen/text.h"

#include <array>
#include <map>
#include <string>
#include <utility>

namespace dilemma::sub_screen {

using GlyphPainters = std::array<GlyphPainter, face_count>;

class GlyphStore final : public TextSource {
public:
    GlyphStore(AssetLibrary& assets, GlyphPainters painters, LetterAtlas letters)
        : m_assets(&assets), m_painters(std::move(painters)), m_letters(std::move(letters))
    {
    }

    [[nodiscard]] Text text(const TextStyle& style, const std::wstring& words) override;

private:
    [[nodiscard]] PaintedGlyph painted(const TextStyle& style, wchar_t letter) const;
    [[nodiscard]] const Glyph& glyph(const TextStyle& style, wchar_t letter);

    AssetLibrary* m_assets;
    GlyphPainters m_painters;
    LetterAtlas m_letters;
    std::map<std::pair<TextStyle, wchar_t>, Glyph> m_glyphs;
};

}
