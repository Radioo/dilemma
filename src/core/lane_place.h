#pragma once

namespace dilemma {

struct LaneScroll {
    double now = 0.0;
    double pixels_per_step = 0.0;
    double judgement_line = 0.0;
};

struct LaserSection {
    double place = 0.0;
    double length = 0.0;
};

struct LaserEnds {
    float far_end = 0.0F;
    float near_end = 0.0F;
};

[[nodiscard]] float lane_y(const LaneScroll& scroll, double place);
[[nodiscard]] LaserEnds exact_laser(const LaneScroll& scroll, const LaserSection& section, const LaserEnds& drawn);
[[nodiscard]] float lost_to_rounding(float y);

}
