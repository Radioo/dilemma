#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace dilemma::output_pairs {

constexpr int pair_count = 4;
constexpr int pair_channels = 2;
constexpr int stereo_outputs = pair_channels;
constexpr int all_outputs = pair_count * pair_channels;

struct AmpAttenuation {
    std::uint8_t sound;
    std::uint8_t headphone;
    std::uint8_t external;
    std::uint8_t woofer;
};

using PairGains = std::array<float, pair_count>;

[[nodiscard]] int outputs_to_open(int wanted, long available);
[[nodiscard]] PairGains gains(const AmpAttenuation& attenuation);
[[nodiscard]] float sample(std::span<const float> stereo, std::size_t frame, int output, const PairGains& gains);

}
