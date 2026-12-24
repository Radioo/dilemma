#pragma once

namespace dilemma::lane_speed {

inline constexpr int slowest_tenths = 5;
inline constexpr int fastest_tenths = 99;

[[nodiscard]] constexpr int sixteenths_of(int tenths)
{
    constexpr int sixteenths = 16;
    constexpr int parts = 10;
    return (tenths * sixteenths + parts - 1) / parts;
}

[[nodiscard]] constexpr int tenths_of(int sixteenths)
{
    constexpr int parts = 16;
    constexpr int tenths = 10;
    return sixteenths * tenths / parts;
}

}
