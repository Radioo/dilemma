#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <vector>

namespace dilemma::song_halves {

struct LaserLine {
    std::int32_t start_tick;
    std::int32_t length;
    std::int32_t start_position;
    std::int32_t end_position;
};

struct ChartEffect {
    std::int32_t event = 0;
    std::uintptr_t kind = 0;
    std::uintptr_t objects = 0;
    float value = 0.0F;

    bool operator==(const ChartEffect&) const = default;
};

[[nodiscard]] std::optional<std::int32_t> laser_position_at(const LaserLine& line, std::int32_t tick);
[[nodiscard]] std::optional<std::int32_t> laser_slam_position_at(const LaserLine& slam, std::int32_t tick);
[[nodiscard]] std::optional<double> laser_position_half_tick_after(const LaserLine& line, std::int32_t tick);
[[nodiscard]] std::int16_t halfway_turn(std::int16_t now, std::int16_t next);
[[nodiscard]] std::uint32_t held_after_second_poll(std::uint32_t frame_start, std::uint32_t second);
[[nodiscard]] std::vector<ChartEffect> effects_halfway(
    std::span<const ChartEffect> now, std::span<const ChartEffect> next);

}
