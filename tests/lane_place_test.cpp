#include "core/lane_place.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

using Catch::Approx;

namespace {

constexpr double judgement_line = 1458.0;

}

TEST_CASE("a note is drawn between two pixels when the scroll puts it there")
{
    const dilemma::LaneScroll scroll{.now = 100.0, .pixels_per_step = 3.475, .judgement_line = judgement_line};
    CHECK(dilemma::lane_y(scroll, 110.0) == Approx(1423.25));
    CHECK(dilemma::lane_y(scroll, 90.0) == Approx(1492.75));
}

TEST_CASE("equal scroll steps move a note by equal distances")
{
    const auto y_at = [](double now) {
        return dilemma::lane_y({.now = now, .pixels_per_step = 2.5, .judgement_line = judgement_line}, 100.0);
    };
    CHECK(y_at(80.5) - y_at(80.0) == Approx(1.25));
    CHECK(y_at(81.0) - y_at(80.5) == Approx(1.25));
    CHECK(y_at(81.5) - y_at(81.0) == Approx(1.25));
}

TEST_CASE("a laser gets back the pixel parts its two ends lost to rounding")
{
    const dilemma::LaneScroll scroll{.now = 100.0, .pixels_per_step = 3.475, .judgement_line = 972.0};
    const dilemma::LaserEnds ends = dilemma::exact_laser(scroll, {.place = 110.0, .length = 10.0}, {902.0F, 937.0F});
    CHECK(ends.far_end == Approx(902.5));
    CHECK(ends.near_end == Approx(937.25));
}

TEST_CASE("a slam keeps the height the game gave it, measured from its exact far end")
{
    const auto [now, rounded_end, exact_end] = GENERATE(table<double, float, double>({
        {100.0, 937.0F, 937.25},
        {100.1, 937.0F, 937.5975},
        {100.2, 937.0F, 937.945},
    }));
    const dilemma::LaneScroll scroll{.now = now, .pixels_per_step = 3.475, .judgement_line = 972.0};
    const dilemma::LaserEnds ends
        = dilemma::exact_laser(scroll, {.place = 110.0, .length = 0.0}, {rounded_end, rounded_end + 100.0F});
    CHECK(ends.far_end == Approx(exact_end));
    CHECK(ends.near_end == Approx(exact_end + 100.0));
}

TEST_CASE("rounding toward zero loses the pixel part of a position")
{
    CHECK(dilemma::lost_to_rounding(937.25F) == Approx(0.25));
    CHECK(dilemma::lost_to_rounding(-3.5F) == Approx(-0.5));
    CHECK(dilemma::lost_to_rounding(12.0F) == Approx(0.0));
}

TEST_CASE("a laser keeps its exact ends while it comes in over the top of the lane")
{
    const dilemma::LaneScroll scroll{.now = 0.0, .pixels_per_step = 1.0, .judgement_line = 972.0};
    const dilemma::LaserEnds ends = dilemma::exact_laser(scroll, {.place = 961.1, .length = 14.8}, {-3.0F, 10.0F});
    CHECK(ends.far_end == Approx(-3.9));
    CHECK(ends.near_end == Approx(10.9));
}
