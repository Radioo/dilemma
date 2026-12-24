#include "features/letter_pictures.h"

#include "core/remembered.h"
#include "core/wait_queue.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <windows.h>

#include <algorithm>
#include <compare>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <exception>
#include <format>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace dilemma::letter_pictures {

namespace {

constexpr MAT2 upright{.eM11 = {.fract = 0, .value = 1}, .eM12 = {}, .eM21 = {}, .eM22 = {.fract = 0, .value = 1}};

struct Letter {
    std::string font;
    LONG height = 0;
    LONG weight = 0;
    BYTE char_set = 0;
    UINT code = 0;

    auto operator<=>(const Letter&) const = default;
};

struct Picture {
    GLYPHMETRICS metrics{};
    std::vector<std::byte> pixels;
};

Layout g_layout;
Remembered<Letter, Picture> g_pictures;
WaitQueue<Letter> g_letters_seen;

LOGFONTA font_of(HDC canvas)
{
    LOGFONTA font{};
    GetObjectA(GetCurrentObject(canvas, OBJ_FONT), sizeof(font), &font);
    return font;
}

std::optional<Picture> draw(HDC canvas, UINT code)
{
    Picture picture;
    const DWORD size = GetGlyphOutlineA(canvas, code, GGO_GRAY8_BITMAP, &picture.metrics, 0, nullptr, &upright);
    if (size == GDI_ERROR) {
        return std::nullopt;
    }
    picture.pixels.resize(size);
    if (size != 0
        && GetGlyphOutlineA(canvas, code, GGO_GRAY8_BITMAP, &picture.metrics, size, picture.pixels.data(), &upright)
            == GDI_ERROR) {
        return std::nullopt;
    }
    return picture;
}

DWORD copy_picture(const Picture& picture, GLYPHMETRICS& metrics, void* pixels)
{
    metrics = picture.metrics;
    if (pixels != nullptr) {
        std::memcpy(pixels, picture.pixels.data(), picture.pixels.size());
    }
    return static_cast<DWORD>(picture.pixels.size());
}

class MenuFont {
public:
    MenuFont(const Letter& like, LONG height)
        : m_canvas(CreateCompatibleDC(nullptr)),
          m_font(CreateFontA(height, 0, 1, 0, like.weight, 0, 0, 0, like.char_set, OUT_TT_ONLY_PRECIS, 0, PROOF_QUALITY,
              0, like.font.c_str())),
          m_height(height)
    {
        SelectObject(m_canvas, m_font);
    }
    MenuFont(const MenuFont&) = delete;
    MenuFont(MenuFont&&) = delete;
    MenuFont& operator=(const MenuFont&) = delete;
    MenuFont& operator=(MenuFont&&) = delete;
    ~MenuFont()
    {
        DeleteDC(m_canvas);
        DeleteObject(m_font);
    }

    void draw_ahead(Letter letter) const
    {
        letter.height = m_height;
        if (g_pictures.find(letter)) {
            return;
        }
        if (std::optional<Picture> drawn = draw(m_canvas, letter.code)) {
            g_pictures.remember(std::move(letter), std::move(*drawn));
        }
    }

private:
    HDC m_canvas;
    HFONT m_font;
    LONG m_height;
};

using MenuFonts = std::vector<std::unique_ptr<MenuFont>>;

MenuFonts make_fonts(const Letter& like)
{
    MenuFonts fonts;
    std::ranges::transform(g_layout.heights, std::back_inserter(fonts),
        [&](LONG height) { return std::make_unique<MenuFont>(like, height); });
    return fonts;
}

void draw_letters_ahead()
{
    Letter letter = g_letters_seen.wait_for_next();
    const MenuFonts fonts = make_fonts(letter);
    for (;; letter = g_letters_seen.wait_for_next()) {
        for (const auto& font : fonts) {
            font->draw_ahead(letter);
        }
    }
}

int thread_main(void*)
{
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_LOWEST);
    try {
        draw_letters_ahead();
    } catch (const std::exception& error) {
        game_log::write(std::format("music select: drawing letters ahead stopped, {}", error.what()));
    }
    return 0;
}

void draw_ahead_like(const Letter& letter)
{
    static const int worker
        = g_layout.thread_create.get()(thread_main, nullptr, avs::worker_stack_size, avs::loader_priority);
    if (worker > 0) {
        g_letters_seen.add(letter);
    }
}

std::optional<Picture> picture_of(HDC canvas, UINT code)
{
    const LOGFONTA font = font_of(canvas);
    const Letter letter{.font = static_cast<const char*>(font.lfFaceName),
        .height = font.lfHeight,
        .weight = font.lfWeight,
        .char_set = font.lfCharSet,
        .code = code};
    if (std::optional<Picture> known = g_pictures.find(letter)) {
        return known;
    }
    std::optional<Picture> drawn = draw(canvas, code);
    if (drawn) {
        g_pictures.remember(letter, *drawn);
        if (letter.font == g_layout.menu_font) {
            draw_ahead_like(letter);
        }
    }
    return drawn;
}

DWORD WINAPI known_glyph_outline(
    HDC canvas, UINT code, UINT format, LPGLYPHMETRICS metrics, DWORD size, LPVOID pixels, const MAT2* transform)
{
    const std::optional<Picture> picture = format == GGO_GRAY8_BITMAP ? picture_of(canvas, code) : std::nullopt;
    if (picture && (pixels == nullptr || size >= picture->pixels.size())) {
        return copy_picture(*picture, *metrics, pixels);
    }
    return GetGlyphOutlineA(canvas, code, format, metrics, size, pixels, transform);
}

}

bool install(const Layout& layout)
{
    if (!game::matches(layout.letter_drawn)) {
        return false;
    }
    g_layout = layout;
    game::replace_import(game::address(layout.get_glyph_outline_import), &known_glyph_outline);
    return true;
}

}
