#pragma once

#include <array>
#include <cstddef>

namespace dilemma::offset_text {

enum class Mark {
    plus,
    minus,
    digit
};

struct Glyph {
    Mark mark = Mark::digit;
    int digit = 0;
};

inline constexpr std::size_t most_glyphs = 4;
inline constexpr std::size_t offset_glyphs = 3;

struct Text {
    std::array<Glyph, most_glyphs> glyphs{};
    std::size_t count = 0;
};

inline constexpr std::size_t digit_count = 10;

struct Font {
    std::array<const char*, digit_count> digits;
    const char* plus;
    const char* minus;
};

[[nodiscard]] Text of(int value);
[[nodiscard]] const char* sprite_of(const Font& font, Glyph glyph);

}
