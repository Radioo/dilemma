#include "core/song_halves.h"

#include <algorithm>
#include <cstdlib>

namespace dilemma::song_halves {

namespace {

constexpr double half_tick = 0.5;
constexpr std::int32_t leftmost = 0;
constexpr std::int32_t rightmost = 127;
constexpr std::int32_t straight_line_limit = 1;
constexpr std::uint32_t note_buttons = 0x3F;

}

std::optional<std::int32_t> laser_position_half_tick_after(const LaserLine& line, std::int32_t tick)
{
    const std::int32_t elapsed = tick - line.start_tick;
    const std::int32_t travel = line.end_position - line.start_position;
    if (elapsed < 0 || elapsed >= line.length || std::abs(travel) <= straight_line_limit) {
        return std::nullopt;
    }
    const double per_tick = static_cast<double>(travel) / static_cast<double>(line.length);
    const auto position
        = static_cast<std::int32_t>((static_cast<double>(elapsed) + half_tick) * per_tick + line.start_position);
    return std::clamp(position, leftmost, rightmost);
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

}
