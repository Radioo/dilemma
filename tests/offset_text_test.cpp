#include "core/offset_text.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <string>

namespace offset_text = dilemma::offset_text;

namespace {

std::string spelled(int value)
{
    const offset_text::Text text = offset_text::of(value);
    std::string out;
    for (std::size_t i = 0; i < text.count; ++i) {
        const offset_text::Glyph glyph = text.glyphs[i];
        if (glyph.mark == offset_text::Mark::plus) {
            out += '+';
        } else if (glyph.mark == offset_text::Mark::minus) {
            out += '-';
        } else {
            out += static_cast<char>('0' + glyph.digit);
        }
    }
    return out;
}

}

TEST_CASE("An offset is written as a sign and its digits, and zero as a bare 0")
{
    const auto [value, expected] = GENERATE(table<int, std::string>({
        {0, "0"},
        {1, "+1"},
        {-1, "-1"},
        {9, "+9"},
        {10, "+10"},
        {-12, "-12"},
        {64, "+64"},
        {-64, "-64"},
        {100, "+100"},
        {-133, "-133"},
    }));
    CHECK(spelled(value) == expected);
}

TEST_CASE("A glyph is drawn with the sprite of its font that matches it")
{
    const offset_text::Font font{
        .digits = {"d0", "d1", "d2", "d3", "d4", "d5", "d6", "d7", "d8", "d9"}, .plus = "p", .minus = "m"};
    const offset_text::Text text = offset_text::of(-37);
    CHECK(std::string{offset_text::sprite_of(font, text.glyphs[0])} == "m");
    CHECK(std::string{offset_text::sprite_of(font, text.glyphs[1])} == "d3");
    CHECK(std::string{offset_text::sprite_of(font, text.glyphs[2])} == "d7");
    CHECK(std::string{offset_text::sprite_of(font, offset_text::of(4).glyphs[0])} == "p");
}
