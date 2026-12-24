#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace dilemma::play_offsets {

inline constexpr std::size_t audio = 0;
inline constexpr std::size_t video = 1;
inline constexpr std::size_t settings = 2;
inline constexpr std::size_t keys = 12;
inline constexpr int limit_ms = 64;

using Keypad = std::array<std::uint8_t, keys>;

struct Moment {
    bool matching = false;
    bool first_track = false;
    std::optional<Keypad> held;
    bool audio_editable = true;
};

void follow(const Moment& moment);
void set(std::size_t setting, int value);
void read_keypad(const Keypad& held, bool editing, bool audio_editable);
[[nodiscard]] int value(std::size_t setting);
[[nodiscard]] bool any_set();

template <std::size_t Setting> [[nodiscard]] int value_of()
{
    return value(Setting);
}

template <std::size_t Setting> void set_value(int value)
{
    set(Setting, value);
}

}
