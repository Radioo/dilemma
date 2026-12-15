#pragma once

#include <cstdint>

namespace dilemma::tick_units {

inline constexpr double native_ticks_per_second = 120.0;
inline constexpr double stock_ticks_per_second = 60.0;

[[nodiscard]] constexpr std::int32_t doubled(std::int32_t ticks)
{
    return ticks * 2;
}

[[nodiscard]] constexpr std::int32_t stock_ticks(std::int32_t ticks)
{
    return ticks >> 1;
}

[[nodiscard]] constexpr std::int32_t whole_frame_ticks(std::int32_t ticks)
{
    return ticks < 0 ? ticks : doubled(stock_ticks(ticks));
}

[[nodiscard]] constexpr std::int32_t followed_laser_ticks(std::int32_t ticks, std::int32_t knob_turn)
{
    return knob_turn == 0 ? whole_frame_ticks(ticks) : ticks;
}

struct LaserJudge {
    std::int32_t tick = 0;
    std::int32_t grace = 0;
};

[[nodiscard]] constexpr std::int32_t laser_grace_to_count_down(std::int32_t grace, const LaserJudge& before)
{
    const bool between_frames = before.tick % 2 != 0;
    if (!between_frames) {
        return grace;
    }
    return before.grace != 0 ? before.grace + 1 : 0;
}

[[nodiscard]] std::uint32_t doubled_register(std::uint32_t ticks);
[[nodiscard]] std::uint32_t stock_ticks_register(std::uint32_t ticks);
[[nodiscard]] std::uint32_t stock_ticks_after_subtracting(std::uint32_t value, std::int32_t subtrahend);

void double_chart(std::uintptr_t chart);

}
