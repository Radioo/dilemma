#include "core/lane_place.h"

#include <cmath>

namespace dilemma {

namespace {

constexpr float rounded_end_pixels = 1.0F;
constexpr float two_rounded_ends_pixels = 2.0F;

}

float lane_y(const LaneScroll& scroll, double place)
{
    return static_cast<float>((scroll.now - place) * scroll.pixels_per_step + scroll.judgement_line);
}

LaserEnds exact_laser(const LaneScroll& scroll, const LaserSection& section, const LaserEnds& drawn)
{
    const float far_end = lane_y(scroll, section.place + section.length);
    const auto exact_height = static_cast<float>(section.length * scroll.pixels_per_step);
    const float drawn_height = drawn.near_end - drawn.far_end;
    const float lost_height = exact_height - drawn_height;
    const bool game_set_the_height = lost_height <= -rounded_end_pixels || lost_height >= two_rounded_ends_pixels;
    return {.far_end = far_end, .near_end = far_end + (game_set_the_height ? drawn_height : exact_height)};
}

float lost_to_rounding(float y)
{
    return y - std::trunc(y);
}

}
