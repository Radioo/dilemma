#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <span>
#include <vector>

namespace dilemma {

inline constexpr std::size_t wave_format_size = 18;

struct WaveSound {
    std::array<std::byte, wave_format_size> format{};
    std::vector<std::byte> samples;
};

[[nodiscard]] std::optional<WaveSound> decode_wave(std::span<std::byte> wave);

}
