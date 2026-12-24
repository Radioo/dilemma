#include "core/offset_text.h"

#include "core/units.h"

#include <cstdlib>

namespace dilemma::offset_text {

namespace {

void add(Text& text, Glyph glyph)
{
    text.glyphs[text.count] = glyph;
    ++text.count;
}

}

Text of(int value)
{
    Text text;
    if (value != 0) {
        add(text, {.mark = value > 0 ? Mark::plus : Mark::minus, .digit = 0});
    }
    const int size = std::abs(value);
    int place = 1;
    while (size / place >= units::decimal_base) {
        place *= units::decimal_base;
    }
    for (; place > 0; place /= units::decimal_base) {
        add(text, {.mark = Mark::digit, .digit = size / place % units::decimal_base});
    }
    return text;
}

const char* sprite_of(const Font& font, Glyph glyph)
{
    switch (glyph.mark) {
    case Mark::plus:
        return font.plus;
    case Mark::minus:
        return font.minus;
    case Mark::digit:
        break;
    }
    return font.digits[static_cast<std::size_t>(glyph.digit)];
}

}
