#include "features/tick_units.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>

using dilemma::tick_units::followed_laser_ticks;
using dilemma::tick_units::laser_grace_to_count_down;
using dilemma::tick_units::whole_frame_ticks;

TEST_CASE("the chart is read at whole frames only")
{
    CHECK(whole_frame_ticks(-1) == -1);
    CHECK(whole_frame_ticks(0) == 0);
    CHECK(whole_frame_ticks(1) == 0);
    CHECK(whole_frame_ticks(270) == 270);
    CHECK(whole_frame_ticks(271) == 270);
}

TEST_CASE("a still knob meets the laser where the frame start left it, a moving one where it is now")
{
    CHECK(followed_laser_ticks(21, 0) == 20);
    CHECK(followed_laser_ticks(20, 0) == 20);
    CHECK(followed_laser_ticks(21, 3) == 21);
    CHECK(followed_laser_ticks(21, -3) == 21);
}

TEST_CASE("the time a still knob keeps following a laser counts down on whole frames only")
{
    CHECK(laser_grace_to_count_down(5, {.tick = 20, .grace = 3}) == 5);
    CHECK(laser_grace_to_count_down(5, {.tick = 21, .grace = 3}) == 4);
    CHECK(laser_grace_to_count_down(1, {.tick = 21, .grace = 1}) == 2);
    CHECK(laser_grace_to_count_down(5, {.tick = 21, .grace = 0}) == 0);
}

TEST_CASE("a still knob follows a slope for as many frames as in the unmodified game")
{
    constexpr int joint = 40;
    int grace = 0;
    int last_followed = 0;
    for (int tick = 2; tick <= 80; ++tick) {
        if (tick <= joint + 1) {
            grace = std::max(laser_grace_to_count_down(5, {.tick = tick, .grace = grace}) - 1, 0);
        }
        if (tick >= joint && grace > 0) {
            last_followed = tick;
            grace = laser_grace_to_count_down(grace, {.tick = tick, .grace = grace}) - 1;
        }
    }
    CHECK(last_followed / 2 == joint / 2 + 3);
}
