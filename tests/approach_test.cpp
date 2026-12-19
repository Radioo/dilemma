#include "core/approach.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <algorithm>

using namespace dilemma;
using Catch::Matchers::WithinAbs;

namespace {

double gap_after_game_step(const Approach& approach, double gap)
{
    return gap - std::min((1.0 - approach.kept_per_frame) * gap, approach.step_limit);
}

constexpr double close = 1e-9;

}

TEST_CASE("the game's own step from a frame before gives the frame's gap again", "[approach]")
{
    const Approach glide{.kept_per_frame = 0.7};
    CHECK_THAT(gap_after_game_step(glide, gap_a_frame_before(glide, 3.0)), WithinAbs(3.0, close));
    const Approach limited{.kept_per_frame = 0.5, .step_limit = 1.2};
    for (const double gap : {0.1, 1.2, 1.3, 5.0}) {
        CHECK_THAT(gap_after_game_step(limited, gap_a_frame_before(limited, gap)), WithinAbs(gap, close));
    }
}

TEST_CASE("two half frames close the gap as much as one frame", "[approach]")
{
    const Approach glide{.kept_per_frame = 0.7};
    const double halfway = gap_half_a_frame_after(glide, 2.0);
    CHECK(halfway < 2.0);
    CHECK_THAT(gap_half_a_frame_after(glide, halfway), WithinAbs(gap_after_game_step(glide, 2.0), close));
}

TEST_CASE("half a frame before a gap is halfway to the frame before", "[approach]")
{
    const Approach glide{.kept_per_frame = 0.25};
    CHECK_THAT(gap_half_a_frame_before(glide, 1.0), WithinAbs(2.0, close));
    const Approach limited{.kept_per_frame = 0.5, .step_limit = 1.2};
    CHECK_THAT(gap_half_a_frame_before(limited, 10.0), WithinAbs(10.6, close));
}

TEST_CASE("a step at its limit is halved", "[approach]")
{
    const Approach limited{.kept_per_frame = 0.5, .step_limit = 1.2};
    CHECK_THAT(gap_half_a_frame_after(limited, 10.0), WithinAbs(9.4, close));
}

TEST_CASE("a closed gap stays closed", "[approach]")
{
    const Approach glide{.kept_per_frame = 0.7};
    CHECK_THAT(gap_half_a_frame_after(glide, 0.0), WithinAbs(0.0, close));
    CHECK_THAT(gap_a_frame_before(glide, 0.0), WithinAbs(0.0, close));
}

TEST_CASE("the way round a wheel is the one the game takes", "[approach]")
{
    CHECK_THAT(gap_round_wheel(9.0, 1.0, 10), WithinAbs(-2.0, close));
    CHECK_THAT(gap_round_wheel(1.0, 9.0, 10), WithinAbs(2.0, close));
    CHECK_THAT(gap_round_wheel(6.0, 1.0, 10), WithinAbs(5.0, close));
}
