#pragma once

#include "sub_screen/letter_atlas.h"
#include "sub_screen/text.h"
#include "sub_screen/texture_sheet.h"

#include <windows.h>

#include <filesystem>
#include <memory>
#include <string>
#include <type_traits>

namespace dilemma::sub_screen {

struct GdiDelete {
    void operator()(HGDIOBJ object) const { DeleteObject(object); }
};

struct DcDelete {
    void operator()(HDC context) const { DeleteDC(context); }
};

struct FontDelete {
    void operator()(HANDLE font) const { RemoveFontMemResourceEx(font); }
};

struct PaintedGlyph {
    TextureSheet sheet;
    int start = 0;
    int advance = 0;
    int rise = 0;
};

struct FontFace {
    std::wstring name;
    BYTE charset = ANSI_CHARSET;
};

class GlyphPainter {
public:
    GlyphPainter(const std::filesystem::path& font_file, FontFace face);

    [[nodiscard]] PaintedGlyph paint(const TextStyle& style, wchar_t letter) const;
    [[nodiscard]] PaintedGlyph paint(const TextStyle& style, const LetterPicture& letter) const;

private:
    std::unique_ptr<std::remove_pointer_t<HANDLE>, FontDelete> m_font;
    FontFace m_face;
};

}
