#include "sub_screen/glyph_painter.h"

#include "core/units.h"
#include "sub_screen/file_bytes.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <utility>
#include <vector>

namespace dilemma::sub_screen {

namespace {

constexpr int enlargement = 4;
constexpr int bearing_room = 2;
constexpr int bytes_per_pixel = 4;
constexpr int opaque = 255;
constexpr int most_coverage = 64;
constexpr int outline_shade = 0x22;
constexpr COLORREF white = RGB(opaque, opaque, opaque);

using GdiObject = std::unique_ptr<std::remove_pointer_t<HGDIOBJ>, GdiDelete>;

class Selected {
public:
    Selected(HDC context, HGDIOBJ object) : m_context(context), m_before(SelectObject(context, object)) {}
    Selected(const Selected&) = delete;
    Selected(Selected&&) = delete;
    Selected& operator=(const Selected&) = delete;
    Selected& operator=(Selected&&) = delete;
    ~Selected() { SelectObject(m_context, m_before); }

private:
    HDC m_context;
    HGDIOBJ m_before;
};

struct Canvas {
    int width = 0;
    int height = 0;
    GdiObject bitmap;
    std::span<std::uint8_t> pixels;
};

struct Coverage {
    int width = 0;
    int height = 0;
    std::vector<int> amounts;
};

struct LetterPlace {
    int left = 0;
    int top = 0;
};

GdiObject create_font(const FontFace& face, int height)
{
    return GdiObject(CreateFontW(height, 0, 1, 0, FW_NORMAL, FALSE, FALSE, FALSE, face.charset, OUT_TT_ONLY_PRECIS,
        CLIP_DEFAULT_PRECIS, PROOF_QUALITY, DEFAULT_PITCH, face.name.c_str()));
}

Canvas create_canvas(HDC context, int width, int height)
{
    BITMAPINFO info{};
    info.bmiHeader = {.biSize = sizeof(BITMAPINFOHEADER),
        .biWidth = width,
        .biHeight = -height,
        .biPlanes = 1,
        .biBitCount = bytes_per_pixel * units::bits_per_byte,
        .biCompression = BI_RGB};
    void* pixels = nullptr;
    GdiObject bitmap(CreateDIBSection(context, &info, DIB_RGB_COLORS, &pixels, nullptr, 0));
    if (bitmap == nullptr) {
        throw std::runtime_error("Windows refused a text bitmap");
    }
    const std::size_t bytes = static_cast<std::size_t>(width) * static_cast<std::size_t>(height)
        * static_cast<std::size_t>(bytes_per_pixel);
    return {.width = width,
        .height = height,
        .bitmap = std::move(bitmap),
        .pixels = {static_cast<std::uint8_t*>(pixels), bytes}};
}

void add_letter_path(HDC context, const LetterPlace& place, wchar_t letter)
{
    BeginPath(context);
    TextOutW(context, place.left, place.top, &letter, 1);
    EndPath(context);
}

Coverage shrunk(HDC context, int width, int height)
{
    const Canvas small = create_canvas(context, width, height);
    const std::unique_ptr<std::remove_pointer_t<HDC>, DcDelete> small_context(CreateCompatibleDC(context));
    {
        const Selected canvas(small_context.get(), small.bitmap.get());
        SetStretchBltMode(small_context.get(), HALFTONE);
        SetBrushOrgEx(small_context.get(), 0, 0, nullptr);
        StretchBlt(small_context.get(), 0, 0, width, height, context, 0, 0, width * enlargement, height * enlargement,
            SRCCOPY);
        GdiFlush();
    }
    Coverage coverage{.width = width, .height = height};
    for (std::size_t offset = 0; offset < small.pixels.size(); offset += bytes_per_pixel) {
        coverage.amounts.push_back(small.pixels[offset]);
    }
    return coverage;
}

struct OutlineJob {
    FontFace face;
    TextStyle style;
    wchar_t letter = 0;
    int width = 0;
    int height = 0;
    int start = 0;
};

Coverage outline_coverage(HDC context, const OutlineJob& job)
{
    const Canvas large = create_canvas(context, job.width * enlargement, job.height * enlargement);
    const Selected canvas(context, large.bitmap.get());
    const GdiObject font = create_font(job.face, job.style.size * enlargement);
    const Selected chosen_font(context, font.get());
    SetBkMode(context, TRANSPARENT);
    SetTextColor(context, white);
    const LetterPlace place{.left = job.start * enlargement, .top = job.style.outline * enlargement};
    if (job.style.outline > 0) {
        const GdiObject pen(CreatePen(PS_SOLID, job.style.outline * enlargement, white));
        const Selected chosen_pen(context, pen.get());
        add_letter_path(context, place, job.letter);
        StrokePath(context);
    }
    const Selected brush(context, GetStockObject(WHITE_BRUSH));
    add_letter_path(context, place, job.letter);
    FillPath(context);
    return shrunk(context, job.width, job.height);
}

struct PlainLetter {
    GLYPHMETRICS metrics{};
    TEXTMETRICW font{};
    std::vector<std::uint8_t> coverage;
};

PlainLetter plain_letter(HDC context, wchar_t letter)
{
    PlainLetter plain;
    GetTextMetricsW(context, &plain.font);
    const MAT2 upright{.eM11 = {.value = 1}, .eM22 = {.value = 1}};
    const DWORD bytes = GetGlyphOutlineW(context, letter, GGO_GRAY8_BITMAP, &plain.metrics, 0, nullptr, &upright);
    if (bytes != GDI_ERROR && bytes != 0) {
        plain.coverage.resize(bytes);
        GetGlyphOutlineW(context, letter, GGO_GRAY8_BITMAP, &plain.metrics, bytes, plain.coverage.data(), &upright);
    }
    return plain;
}

int coverage_at(const PlainLetter& plain, int x, int y)
{
    const auto width = static_cast<int>(plain.metrics.gmBlackBoxX);
    const auto height = static_cast<int>(plain.metrics.gmBlackBoxY);
    if (plain.coverage.empty() || x < 0 || y < 0 || x >= width || y >= height) {
        return 0;
    }
    const int row = (width + bytes_per_pixel - 1) / bytes_per_pixel * bytes_per_pixel;
    return opaque * plain.coverage[static_cast<std::size_t>(y * row + x)] / most_coverage;
}

std::array<std::uint8_t, bytes_per_pixel> mixed(int outline, int letter)
{
    const int behind = outline * (opaque - letter) / opaque;
    const int alpha = letter + behind;
    const int shade = alpha == 0 ? 0 : (letter * opaque + behind * outline_shade) / alpha;
    const auto channel = static_cast<std::uint8_t>(shade);
    return {channel, channel, channel, static_cast<std::uint8_t>(alpha)};
}

}

GlyphPainter::GlyphPainter(const std::filesystem::path& font_file, FontFace face) : m_face(std::move(face))
{
    std::vector<std::uint8_t> bytes = read_file(font_file);
    DWORD fonts = 0;
    m_font.reset(AddFontMemResourceEx(bytes.data(), static_cast<DWORD>(bytes.size()), nullptr, &fonts));
    if (m_font == nullptr) {
        throw std::runtime_error("Windows refused the sub screen font");
    }
}

PaintedGlyph GlyphPainter::paint(const TextStyle& style, wchar_t letter) const
{
    const std::unique_ptr<std::remove_pointer_t<HDC>, DcDelete> own_context(CreateCompatibleDC(nullptr));
    HDC context = own_context.get();
    PlainLetter plain;
    {
        const GdiObject font = create_font(m_face, style.size);
        const Selected chosen(context, font.get());
        plain = plain_letter(context, letter);
    }
    const int start = style.outline + bearing_room;
    const int advance = plain.metrics.gmCellIncX;
    const int width
        = std::max(advance, static_cast<int>(plain.metrics.gmptGlyphOrigin.x + plain.metrics.gmBlackBoxX)) + 2 * start;
    const int height = static_cast<int>(plain.font.tmHeight) + 2 * style.outline;
    const Coverage outline = outline_coverage(
        context, {.face = m_face, .style = style, .letter = letter, .width = width, .height = height, .start = start});
    PaintedGlyph glyph{.sheet = {.width = width, .height = height}, .start = start, .advance = advance};
    const int left = start + static_cast<int>(plain.metrics.gmptGlyphOrigin.x);
    const int top = style.outline + static_cast<int>(plain.font.tmAscent - plain.metrics.gmptGlyphOrigin.y);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            const int behind = outline.amounts[static_cast<std::size_t>(y * width + x)];
            glyph.sheet.pixels.append_range(mixed(behind, coverage_at(plain, x - left, y - top)));
        }
    }
    return glyph;
}

PaintedGlyph GlyphPainter::paint(const TextStyle& style, const LetterPicture& letter) const
{
    const std::unique_ptr<std::remove_pointer_t<HDC>, DcDelete> own_context(CreateCompatibleDC(nullptr));
    TEXTMETRICW line{};
    {
        const GdiObject font = create_font(m_face, style.size);
        const Selected chosen(own_context.get(), font.get());
        GetTextMetricsW(own_context.get(), &line);
    }
    const int above = style.outline + static_cast<int>(line.tmAscent) + 1 - letter.height;
    const int rise = std::max(0, -above);
    const int height = static_cast<int>(line.tmHeight) + 2 * style.outline + rise;
    PaintedGlyph glyph{.sheet = {.width = letter.width, .height = height}, .advance = letter.width, .rise = rise};
    const std::size_t before = static_cast<std::size_t>(letter.width) * static_cast<std::size_t>(above + rise);
    glyph.sheet.pixels.assign(before * bytes_per_pixel, 0);
    for (const std::uint8_t amount : letter.coverage) {
        glyph.sheet.pixels.append_range(mixed(0, amount));
    }
    glyph.sheet.pixels.resize(
        static_cast<std::size_t>(letter.width) * static_cast<std::size_t>(height) * bytes_per_pixel);
    return glyph;
}

}
