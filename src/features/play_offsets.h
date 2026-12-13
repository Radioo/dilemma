#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::play_offsets {

inline constexpr std::size_t audio = 0;
inline constexpr std::size_t video = 1;
inline constexpr std::size_t settings = 2;
inline constexpr std::size_t keys = 12;

using Keypad = std::array<std::uint8_t, keys>;
using Values = std::array<int, settings>;

void set(const Values& values);
void read_keypad(const Keypad& held, bool editing, bool audio_editable);
[[nodiscard]] int value(std::size_t setting);
[[nodiscard]] bool any_set();

}
