#pragma once

#include "core/units.h"

#include <cstdint>

namespace dilemma::hi_speed_limit {

inline constexpr std::uint16_t limit = 159;
inline constexpr std::uint16_t pad_units_per_sixteenth = 16;
inline constexpr std::uint16_t pad_limit = limit * pad_units_per_sixteenth;

[[nodiscard]] constexpr std::uint8_t low(std::uint16_t value)
{
    return static_cast<std::uint8_t>(value & units::low_byte_mask);
}

[[nodiscard]] constexpr std::uint8_t high(std::uint16_t value)
{
    return static_cast<std::uint8_t>(value >> units::bits_per_byte);
}

}
