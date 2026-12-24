#include "core/millisecond_text.h"

#include <cmath>
#include <format>
#include <string>

namespace dilemma::millisecond_text {

namespace {

constexpr std::array digit_sprites{
    "moji_00", "moji_01", "moji_02", "moji_03", "moji_04", "moji_05", "moji_06", "moji_07", "moji_08", "moji_09"};
constexpr double most_shown = 999.9;

const char* sprite_of(char letter)
{
    switch (letter) {
    case '+':
        return "moji_plus";
    case '-':
        return "moji_minus";
    case '.':
        return "moji_dot";
    case 'm':
        return "moji_m";
    case 's':
        return "moji_s";
    default:
        return digit_sprites[static_cast<std::size_t>(letter - '0')];
    }
}

}

Letters of_early(double milliseconds)
{
    const double size = std::fmin(std::fabs(milliseconds), most_shown);
    Letters letters;
    for (const char letter : std::format("{}{:.1f}ms", milliseconds > 0.0 ? '+' : '-', size)) {
        letters.sprites[letters.count++] = sprite_of(letter);
    }
    return letters;
}

}
