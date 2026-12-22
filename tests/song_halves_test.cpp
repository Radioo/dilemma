#include "core/song_halves.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <optional>
#include <vector>

using namespace dilemma::song_halves;

TEST_CASE("a moving laser is half a tick further along its line", "[song_halves]")
{
    const LaserLine line{.start_tick = 100, .length = 10, .start_position = 0, .end_position = 100};
    CHECK(laser_position_half_tick_after(line, 100) == 5);
    CHECK(laser_position_half_tick_after(line, 104) == 45);
    CHECK(laser_position_half_tick_after(line, 109) == 95);
}

TEST_CASE("a laser line moving left is followed the same way", "[song_halves]")
{
    const LaserLine line{.start_tick = 0, .length = 4, .start_position = 127, .end_position = 0};
    CHECK(laser_position_half_tick_after(line, 0) == 111);
    CHECK(laser_position_half_tick_after(line, 3) == 15.5);
}

TEST_CASE("a laser line outside its ticks gives no position", "[song_halves]")
{
    const LaserLine line{.start_tick = 100, .length = 10, .start_position = 0, .end_position = 100};
    CHECK(laser_position_half_tick_after(line, 99) == std::nullopt);
    CHECK(laser_position_half_tick_after(line, 111) == std::nullopt);
}

TEST_CASE("a laser stays at the end of its line after the last tick", "[song_halves]")
{
    const LaserLine line{.start_tick = 100, .length = 10, .start_position = 0, .end_position = 100};
    CHECK(laser_position_half_tick_after(line, 110) == 100);
    const LaserLine point{.start_tick = 100, .length = 0, .start_position = 0, .end_position = 90};
    CHECK(laser_position_half_tick_after(point, 100) == 90);
}

TEST_CASE("a straight laser line holds its position", "[song_halves]")
{
    const LaserLine straight{.start_tick = 100, .length = 10, .start_position = 60, .end_position = 60};
    CHECK(laser_position_half_tick_after(straight, 105) == 60);
}

TEST_CASE("a slow laser line is half a unit further half a tick later", "[song_halves]")
{
    const LaserLine line{.start_tick = 0, .length = 100, .start_position = 0, .end_position = 100};
    CHECK(laser_position_half_tick_after(line, 40) == 40.5);
}

TEST_CASE("a slam holds its end position until two ticks after it", "[song_halves]")
{
    const LaserLine slam{.start_tick = 100, .length = 3, .start_position = 0, .end_position = 127};
    CHECK(laser_slam_position_at(slam, 99) == std::nullopt);
    CHECK(laser_slam_position_at(slam, 100) == 127);
    CHECK(laser_slam_position_at(slam, 105) == 127);
    CHECK(laser_slam_position_at(slam, 106) == std::nullopt);
    const LaserLine unused{.start_tick = 100, .length = -1, .start_position = 0, .end_position = 127};
    CHECK(laser_slam_position_at(unused, 100) == std::nullopt);
}

TEST_CASE("a laser line has a position on each of its ticks", "[song_halves]")
{
    const LaserLine line{.start_tick = 100, .length = 10, .start_position = 0, .end_position = 100};
    CHECK(laser_position_at(line, 99) == std::nullopt);
    CHECK(laser_position_at(line, 100) == 0);
    CHECK(laser_position_at(line, 105) == 50);
    CHECK(laser_position_at(line, 110) == 100);
    CHECK(laser_position_at(line, 111) == std::nullopt);
    const LaserLine straight{.start_tick = 100, .length = 10, .start_position = 60, .end_position = 60};
    CHECK(laser_position_at(straight, 105) == 60);
    const LaserLine point{.start_tick = 100, .length = 0, .start_position = 20, .end_position = 90};
    CHECK(laser_position_at(point, 100) == 90);
}

TEST_CASE("the lane turns half way to its next angle the short way round", "[song_halves]")
{
    CHECK(halfway_turn(0, 4000) == 2000);
    CHECK(halfway_turn(1000, -1000) == 0);
    CHECK(halfway_turn(32000, -32536) == 32500);
    CHECK(halfway_turn(-32000, 32536) == -32500);
}

TEST_CASE("the second poll keeps note buttons and leaves the others to the frame start", "[song_halves]")
{
    CHECK(held_after_second_poll(0x00, 0x7F) == 0x3F);
    CHECK(held_after_second_poll(0x7F, 0x00) == 0x40);
    CHECK(held_after_second_poll(0x141, 0x02) == 0x142);
}

TEST_CASE("a chart effect that runs on is shown half way to its next value", "[song_halves]")
{
    const std::array now{ChartEffect{.event = 3, .kind = 4, .objects = 0x100, .value = 1.0F}};
    const std::array next{ChartEffect{.event = 3, .kind = 4, .objects = 0x100, .value = 2.0F}};
    const std::vector<ChartEffect> expected{{.event = 3, .kind = 4, .objects = 0x100, .value = 1.5F}};
    CHECK(effects_halfway(now, next) == expected);
}

TEST_CASE("a chart effect that ends or starts with the next tick does not move early", "[song_halves]")
{
    const std::array ending{ChartEffect{.event = 1, .kind = 4, .objects = 0x100, .value = 7.0F}};
    const std::array starting{ChartEffect{.event = 2, .kind = 4, .objects = 0x100, .value = 90.0F}};
    CHECK(effects_halfway(ending, starting) == std::vector<ChartEffect>{ending.begin(), ending.end()});
    CHECK(effects_halfway({}, starting).empty());
}
