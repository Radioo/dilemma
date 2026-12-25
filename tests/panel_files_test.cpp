#include "sub_screen/panel_files.h"

#include "hook/own_files.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cstddef>
#include <stdexcept>
#include <string>

using namespace dilemma::sub_screen;

namespace {

enum class Row {
    first,
    last
};

bool row_is_clear(const TextureSheet& sheet, Row row)
{
    constexpr int bytes_per_pixel = 4;
    constexpr int alpha = 3;
    const int y = row == Row::first ? 0 : sheet.height - 1;
    for (int x = 0; x < sheet.width; ++x) {
        if (sheet.pixels[static_cast<std::size_t>((y * sheet.width + x) * bytes_per_pixel + alpha)] != 0) {
            return false;
        }
    }
    return true;
}

}

TEST_CASE("every animation the sub screen plays is inside the program, with a drawn shape")
{
    AssetLibrary assets(SheetTint::none);
    add_panel_files(assets);
    for (const char* name :
        {"bg", "bg_title", "common_frame", "early_late_all", "early_late_critical", "early_late_near", "early_late_off",
            "keyboard_all", "lower", "option_off", "page_home", "page_music_search", "page_option", "standard",
            "tab_home", "tab_option", "tab_result", "tab_search", "tenkey", "touch_effect", "upper", "upper_plus"}) {
        INFO(name);
        CHECK_FALSE(assets.required_animation(name).pictures.empty());
    }
}

TEST_CASE("the digits of the number pad are inside the program")
{
    AssetLibrary assets(SheetTint::none);
    add_panel_files(assets);
    for (const std::string digit : {"00", "0", "1", "2", "3", "4", "5", "6", "7", "8", "9"}) {
        INFO(digit);
        CHECK_FALSE(assets.image("tenkey_num_" + digit).empty());
    }
}

TEST_CASE("the letters fonts lack are inside the program")
{
    CHECK(panel_letters().contains({.size = 36, .letter = L'\u9F76'}));
}

TEST_CASE("Windows takes the font of the words from the program")
{
    const GlyphPainter painter = word_font();
    const PaintedGlyph wide = painter.paint({.size = 36}, L'\u697D');
    const PaintedGlyph narrow = painter.paint({.size = 36}, L'i');
    CHECK(wide.advance == 36);
    CHECK(narrow.advance < wide.advance / 2);
}

TEST_CASE("codes the games use for accented letters are drawn by the font")
{
    const GlyphPainter painter = word_font();
    const int kanji = painter.paint({.size = 36}, L'\u697D').advance;
    CHECK(painter.paint({.size = 36}, L'\u9F77').advance < kanji);
    CHECK(painter.paint({.size = 36}, L'\u9A6A').advance < kanji);
}

TEST_CASE("letters with a tail are painted whole")
{
    const int size = GENERATE(22, 36, 39);
    const wchar_t letter = GENERATE(L'g', L'j', L'p', L'q', L'y');
    INFO(size << " " << static_cast<int>(letter));
    const TextureSheet sheet = word_font().paint({.size = size}, letter).sheet;
    CHECK(row_is_clear(sheet, Row::first));
    CHECK(row_is_clear(sheet, Row::last));
}

TEST_CASE("a file the program does not hold is reported")
{
    CHECK_THROWS_AS(dilemma::own_file(L"nothing"), std::runtime_error);
}
