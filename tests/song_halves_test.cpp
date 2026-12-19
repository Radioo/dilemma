#include "core/song_halves.h"

#include <catch2/catch_test_macros.hpp>

#include <optional>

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
    CHECK(laser_position_half_tick_after(line, 3) == 15);
}

TEST_CASE("a laser line outside its ticks or without movement gives no position", "[song_halves]")
{
    const LaserLine line{.start_tick = 100, .length = 10, .start_position = 0, .end_position = 100};
    CHECK(laser_position_half_tick_after(line, 99) == std::nullopt);
    CHECK(laser_position_half_tick_after(line, 110) == std::nullopt);
    const LaserLine straight{.start_tick = 100, .length = 10, .start_position = 60, .end_position = 61};
    CHECK(laser_position_half_tick_after(straight, 105) == std::nullopt);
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
