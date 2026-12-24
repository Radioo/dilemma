#include "sub_screen/glyph_store.h"

#include <cstddef>

namespace dilemma::sub_screen {

const Glyph& GlyphStore::glyph(const TextStyle& style, wchar_t letter)
{
    const auto found = m_glyphs.find({style, letter});
    if (found != m_glyphs.end()) {
        return found->second;
    }
    PaintedGlyph painted = m_painters.at(static_cast<std::size_t>(style.face)).paint(style, letter);
    const auto width = static_cast<float>(painted.sheet.width);
    const auto height = static_cast<float>(painted.sheet.height);
    const Picture picture{.corners{{{0.0F, 0.0F, 0.0F, 0.0F}, {width, 0.0F, 1.0F, 0.0F}, {0.0F, height, 0.0F, 1.0F},
                              {width, height, 1.0F, 1.0F}}},
        .sheet = m_assets->add_sheet(std::move(painted.sheet))};
    const Glyph glyph{
        .picture = picture, .start = static_cast<float>(painted.start), .advance = static_cast<float>(painted.advance)};
    return m_glyphs.emplace(std::pair{style, letter}, glyph).first->second;
}

Text GlyphStore::text(const TextStyle& style, const std::wstring& words)
{
    Text text;
    text.reserve(words.size());
    for (const wchar_t letter : words) {
        text.push_back(glyph(style, letter));
    }
    return text;
}

}
