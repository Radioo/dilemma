#include "core/approach.h"

#include <cmath>

namespace dilemma {

namespace {

constexpr double half = 0.5;

bool limited(const Approach& approach, double gap)
{
    return (1.0 - approach.kept_per_frame) * gap > approach.step_limit;
}

}

double gap_a_frame_before(const Approach& approach, double gap)
{
    const double unlimited = gap / approach.kept_per_frame;
    return limited(approach, unlimited) ? gap + approach.step_limit : unlimited;
}

double gap_half_a_frame_before(const Approach& approach, double gap)
{
    return gap_half_a_frame_after(approach, gap_a_frame_before(approach, gap));
}

double gap_half_a_frame_after(const Approach& approach, double gap)
{
    return limited(approach, gap) ? gap - approach.step_limit * half : gap * std::sqrt(approach.kept_per_frame);
}

double gap_round_wheel(double target, double current, int positions)
{
    const double gap = target - current;
    if (std::abs(gap) <= half * positions) {
        return gap;
    }
    return gap > 0.0 ? gap - positions : gap + positions;
}

}
