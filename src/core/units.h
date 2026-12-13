#pragma once

#include <cstdint>

namespace dilemma::units {

inline constexpr int decimal_base = 10;
inline constexpr float half = 0.5F;
inline constexpr double milliseconds_per_second = 1000.0;
inline constexpr unsigned bits_per_byte = 8;
inline constexpr std::uint32_t low_byte_mask = 0xFF;
inline constexpr std::uint32_t low_word_mask = 0xFFFF;

}
