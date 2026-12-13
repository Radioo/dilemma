#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma {

inline constexpr std::size_t keypad_keys = 12;
using KeypadBytes = std::array<std::uint8_t, keypad_keys>;

[[nodiscard]] KeypadBytes keypad_presses(const KeypadBytes& held, const KeypadBytes& previous);

}
