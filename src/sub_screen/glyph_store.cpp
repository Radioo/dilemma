#include "sub_screen/glyph_store.h"

#include <cstddef>

namespace dilemma::sub_screen {

PaintedGlyph GlyphStore::painted(const TextStyle& style, wchar_t letter) const
{
    const GlyphPainter& painter = m_painters.at(static_cast<std::size_t>(style.face));
    const auto picture = m_letters.find({.size = style.size, .letter = letter});
    return picture == m_letters.end() ? painter.paint(style, letter) : painter.paint(style, picture->second);
}

const Glyph& GlyphStore::glyph(const TextStyle& style, wchar_t letter)
{
    const auto found = m_glyphs.find({style, letter});
    if (found != m_glyphs.end()) {
        return found->second;
    }
    PaintedGlyph fresh = painted(style, letter);
    const auto width = static_cast<float>(fresh.sheet.width);
    const auto top = static_cast<float>(-fresh.rise);
    const auto bottom = static_cast<float>(fresh.sheet.height - fresh.rise);
    const Picture picture{.corners{{{0.0F, top, 0.0F, 0.0F}, {width, top, 1.0F, 0.0F}, {0.0F, bottom, 0.0F, 1.0F},
                              {width, bottom, 1.0F, 1.0F}}},
        .sheet = m_assets->add_sheet(std::move(fresh.sheet))};
    const Glyph glyph{
        .picture = picture, .start = static_cast<float>(fresh.start), .advance = static_cast<float>(fresh.advance)};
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
