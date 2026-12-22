#include "core/output_pairs.h"

#include <algorithm>
#include <cmath>

namespace dilemma::output_pairs {

namespace {

constexpr std::uint8_t silent_attenuation = 96;
constexpr float decade = 10.0f;
constexpr float decibels_per_decade = 20.0f;

float gain(std::uint8_t attenuation)
{
    return attenuation >= silent_attenuation ? 0.0f
                                             : std::pow(decade, -static_cast<float>(attenuation) / decibels_per_decade);
}

}

int outputs_to_open(int wanted, long available)
{
    if (wanted == all_outputs && available >= all_outputs) {
        return all_outputs;
    }
    return available >= stereo_outputs ? stereo_outputs : 0;
}

PairGains gains(const AmpAttenuation& attenuation)
{
    const float speakers = gain(attenuation.sound);
    return {speakers, gain(attenuation.woofer), gain(attenuation.headphone), speakers};
}

int mix_channel(int output, int channels)
{
    return output < channels ? output : output % pair_channels;
}

float sample(const Mix& mix, std::size_t frame, int output, const PairGains& gains)
{
    const std::size_t first = frame * static_cast<std::size_t>(mix.channels);
    const float mixed = mix.samples[first + static_cast<std::size_t>(mix_channel(output, mix.channels))];
    return std::clamp(mixed, -1.0f, 1.0f) * gains[static_cast<std::size_t>(output / pair_channels)];
}

}
