#pragma once

#include <cstdint>
#include <optional>

namespace dilemma::song_halves {

struct LaserLine {
    std::int32_t start_tick;
    std::int32_t length;
    std::int32_t start_position;
    std::int32_t end_position;
};

[[nodiscard]] std::optional<std::int32_t> laser_position_half_tick_after(const LaserLine& line, std::int32_t tick);
[[nodiscard]] std::int16_t halfway_turn(std::int16_t now, std::int16_t next);
[[nodiscard]] std::uint32_t held_after_second_poll(std::uint32_t frame_start, std::uint32_t second);

}
