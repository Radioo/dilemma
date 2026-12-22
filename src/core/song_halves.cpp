#include "core/song_halves.h"

#include <algorithm>
#include <numeric>

namespace dilemma::song_halves {

namespace {

constexpr std::int32_t leftmost = 0;
constexpr std::int32_t rightmost = 127;
constexpr std::int32_t slam_ticks_after_end = 2;
constexpr std::uint32_t note_buttons = 0x3F;

std::int32_t position_after(const LaserLine& line, std::int32_t ticks)
{
    const auto travel = static_cast<double>(line.end_position - line.start_position);
    const double per_tick = travel / static_cast<double>(line.length);
    return std::clamp(static_cast<std::int32_t>(ticks * per_tick + line.start_position), leftmost, rightmost);
}

}

std::optional<std::int32_t> laser_position_at(const LaserLine& line, std::int32_t tick)
{
    const std::int32_t elapsed = tick - line.start_tick;
    if (elapsed < 0 || elapsed > line.length) {
        return std::nullopt;
    }
    return line.length > 0 ? position_after(line, elapsed) : std::clamp(line.end_position, leftmost, rightmost);
}

std::optional<std::int32_t> laser_slam_position_at(const LaserLine& slam, std::int32_t tick)
{
    const std::int32_t elapsed = tick - slam.start_tick;
    if (slam.length < 0 || elapsed < 0 || elapsed > slam.length + slam_ticks_after_end) {
        return std::nullopt;
    }
    return slam.end_position;
}

std::optional<double> laser_position_half_tick_after(const LaserLine& line, std::int32_t tick)
{
    const std::optional<std::int32_t> now = laser_position_at(line, tick);
    if (!now) {
        return std::nullopt;
    }
    const std::int32_t next = laser_position_at(line, tick + 1).value_or(*now);
    return std::midpoint(static_cast<double>(*now), static_cast<double>(next));
}

std::int16_t halfway_turn(std::int16_t now, std::int16_t next)
{
    const auto turn = static_cast<std::int16_t>(next - now);
    return static_cast<std::int16_t>(now + turn / 2);
}

std::uint32_t held_after_second_poll(std::uint32_t frame_start, std::uint32_t second)
{
    return (second & note_buttons) | (frame_start & ~note_buttons);
}

std::vector<ChartEffect> effects_halfway(std::span<const ChartEffect> now, std::span<const ChartEffect> next)
{
    std::vector<ChartEffect> halfway{now.begin(), now.end()};
    for (ChartEffect& effect : halfway) {
        const auto later = std::ranges::find(next, effect.event, &ChartEffect::event);
        if (later != next.end()) {
            effect.value = std::midpoint(effect.value, later->value);
        }
    }
    return halfway;
}

}
