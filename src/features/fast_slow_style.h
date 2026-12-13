#pragma once

#include "core/afp_math.h"
#include "features/near_timing.h"

#include <array>

namespace dilemma::fast_slow_style {

struct Tone {
    float red;
    float green;
    float blue;
};

struct Label {
    std::array<const char*, 4> letters;
    Tone tone;
};

inline constexpr float byte = 255.0F;

inline constexpr std::array<Label, near_timing::timings> labels{
    Label{{"moji_f", "moji_a", "moji_s", "moji_t"}, {0xFF / byte, 0x66 / byte, 0x66 / byte}},
    Label{{"moji_s", "moji_l", "moji_o", "moji_w"}, {0x66 / byte, 0x99 / byte, 0xFF / byte}},
};

[[nodiscard]] constexpr const Label& label_of(near_timing::Timing timing)
{
    return labels[static_cast<std::size_t>(timing)];
}

[[nodiscard]] constexpr afp_math::Color painted(const Tone& tone, float alpha)
{
    return {{0.0F, 0.0F, 0.0F, alpha}, {tone.red, tone.green, tone.blue, 0.0F}};
}

[[nodiscard]] constexpr afp_math::Color tinted(const Tone& tone)
{
    return {{tone.red, tone.green, tone.blue, 1.0F}, {0.0F, 0.0F, 0.0F, 0.0F}};
}

}
