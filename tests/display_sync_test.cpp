#include "core/display_sync.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cstdint>

namespace display_sync = dilemma::display_sync;

namespace {

constexpr std::int64_t picture = 80000;

}

TEST_CASE("pictures slide toward the middle of a 120 Hz display's refresh")
{
    const auto [position, shift] = GENERATE(table<double, std::int64_t>({
        {0.5, 0},
        {0.25, 1250},
        {0.75, -1250},
        {0.0, 2500},
    }));
    CHECK(display_sync::picture_shift({.period = 80000, .position = position}, picture) == shift);
}

TEST_CASE("pictures slide toward the middle of every second refresh of a 240 Hz display")
{
    CHECK(display_sync::picture_shift({.period = 40000, .position = 0.25}, picture) == 625);
}

TEST_CASE("a display a thousandth slower than the pictures sets their pace")
{
    CHECK(display_sync::picture_shift({.period = 80080, .position = 0.0}, picture) == 2502);
}

TEST_CASE("a 59.94 Hz display sets the pace of the frames it shows")
{
    CHECK(display_sync::picture_shift({.period = 166834, .position = 0.0}, 166667) == 5213);
}

TEST_CASE("pictures keep their own pace on a display that cannot show them evenly")
{
    const std::int64_t refresh = GENERATE(58182, 66667, 96000, 160000, 79760);
    CHECK(display_sync::picture_shift({.period = refresh, .position = 0.0}, picture) == 0);
}

TEST_CASE("pictures keep their own pace while the display's refresh is unknown")
{
    CHECK(display_sync::picture_shift({.period = 0, .position = 0.0}, picture) == 0);
}

TEST_CASE("a display slower than 120 Hz shows one picture a frame")
{
    const auto [hz, every_picture] = GENERATE(table<double, bool>({
        {59.94, false},
        {60.0, false},
        {100.0, false},
        {119.88, true},
        {120.0, true},
        {164.835, true},
        {0.0, true},
    }));
    CHECK(display_sync::shows_every_picture(hz) == every_picture);
}
