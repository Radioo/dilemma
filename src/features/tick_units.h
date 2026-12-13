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

[[nodiscard]] constexpr std::int32_t stock_ticks_of_crossing(std::int32_t ticks)
{
    return (ticks + 1) >> 1;
}

[[nodiscard]] std::uint32_t doubled_register(std::uint32_t ticks);
[[nodiscard]] std::uint32_t stock_ticks_register(std::uint32_t ticks);
[[nodiscard]] std::uint32_t stock_ticks_after_subtracting(std::uint32_t value, std::int32_t subtrahend);

void double_chart(std::uintptr_t chart);

}
