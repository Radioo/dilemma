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
    Tone pale_tone;
};

inline constexpr float byte = 255.0F;

inline constexpr std::array<Label, near_timing::timings> labels{
    Label{{"moji_f", "moji_a", "moji_s", "moji_t"}, {0xFF / byte, 0x66 / byte, 0x66 / byte},
        {0xFF / byte, 0xCC / byte, 0xCC / byte}},
    Label{{"moji_s", "moji_l", "moji_o", "moji_w"}, {0x66 / byte, 0x99 / byte, 0xFF / byte},
        {0xCC / byte, 0xFF / byte, 0xFF / byte}},
};
inline constexpr Tone exact_tone{1.0F, 1.0F, 1.0F};

[[nodiscard]] constexpr const Label& label_of(near_timing::Timing timing)
{
    return labels[static_cast<std::size_t>(timing)];
}

[[nodiscard]] constexpr const Tone& tone_of(const near_timing::Judgement& judgement, bool swapped)
{
    if (judgement.grade == near_timing::Grade::exact) {
        return exact_tone;
    }
    const bool fast_tone = (judgement.offset < 0) != swapped;
    const Label& label = label_of(fast_tone ? near_timing::Timing::fast : near_timing::Timing::slow);
    return judgement.grade == near_timing::Grade::near_hit ? label.tone : label.pale_tone;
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
