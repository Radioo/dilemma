#pragma once

#include <limits>

namespace dilemma {

struct Approach {
    double kept_per_frame = 0.0;
    double step_limit = std::numeric_limits<double>::infinity();
};

[[nodiscard]] double gap_a_frame_before(const Approach& approach, double gap);
[[nodiscard]] double gap_half_a_frame_before(const Approach& approach, double gap);
[[nodiscard]] double gap_half_a_frame_after(const Approach& approach, double gap);
[[nodiscard]] double gap_round_wheel(double target, double current, int positions);

}
