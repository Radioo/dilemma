#include "core/lane_speed.h"
#include "core/sighting.h"
#include "sub_screen/options_page.h"
#include "sub_screen/picture.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/generators/catch_generators_range.hpp>

namespace dilemma {

TEST_CASE("something seen stays recent for four updates", "[sighting]")
{
    Sighting seen;
    CHECK_FALSE(seen.recent());
    seen.see();
    seen.count_update();
    seen.count_update();
    seen.count_update();
    CHECK(seen.recent());
    seen.count_update();
    CHECK_FALSE(seen.recent());
}

TEST_CASE("a lane speed survives the way to the game's sixteenths and back", "[lane_speed]")
{
    const int tenths = GENERATE(range(lane_speed::slowest_tenths, lane_speed::fastest_tenths + 1));
    CHECK(lane_speed::tenths_of(lane_speed::sixteenths_of(tenths)) == tenths);
}

namespace sub_screen {

TEST_CASE("an offset shows milliseconds only in the games whose offsets are milliseconds", "[settings]")
{
    CHECK(signed_offset(12, OffsetUnit::millisecond) == L"+12ms");
    CHECK(signed_offset(-3, OffsetUnit::step) == L"-3");
    CHECK(signed_offset(3, OffsetUnit::step) == L"+3");
    CHECK(signed_offset(0, OffsetUnit::step) == L"0");
}

TEST_CASE("a picture loses its outermost pixels and keeps every other pixel in place", "[picture]")
{
    const Corners image{
        {{0.0F, 0.0F, 0.5F, 0.0F}, {8.0F, 0.0F, 1.0F, 0.0F}, {0.0F, 4.0F, 0.5F, 0.25F}, {8.0F, 4.0F, 1.0F, 0.25F}}};
    const Corners inner = without_edge_pixels(image);
    CHECK(inner.front().x == 1.0F);
    CHECK(inner.front().y == 1.0F);
    CHECK(inner.front().u == 0.5625F);
    CHECK(inner.front().v == 0.0625F);
    CHECK(inner.back().x == 7.0F);
    CHECK(inner.back().y == 3.0F);
    CHECK(inner.back().u == 0.9375F);
    CHECK(inner.back().v == 0.1875F);
}

namespace {

Pictures one_picture(float width, float height)
{
    Picture picture;
    picture.corners[0] = {.x = 0.0F, .y = 0.0F};
    picture.corners[1] = {.x = width, .y = 0.0F};
    picture.corners[2] = {.x = 0.0F, .y = height};
    picture.corners[3] = {.x = width, .y = height};
    return {picture};
}

}

TEST_CASE("a fitted picture shrinks to its room around the center", "[picture]")
{
    const Pictures fitted_pictures
        = fitted(one_picture(400.0F, 40.0F), {.x = 100.0F, .y = 50.0F}, {.width = 200.0F, .height = 40.0F});
    REQUIRE(fitted_pictures.size() == 1);
    CHECK(fitted_pictures[0].corners[0].x == 0.0F);
    CHECK(fitted_pictures[0].corners[0].y == 40.0F);
    CHECK(fitted_pictures[0].corners[3].x == 200.0F);
    CHECK(fitted_pictures[0].corners[3].y == 60.0F);
}

TEST_CASE("a fitted picture keeps its size when it has room", "[picture]")
{
    const Pictures fitted_pictures
        = fitted(one_picture(40.0F, 20.0F), {.x = 100.0F, .y = 50.0F}, {.width = 200.0F, .height = 40.0F});
    REQUIRE(fitted_pictures.size() == 1);
    CHECK(fitted_pictures[0].corners[0].x == 80.0F);
    CHECK(fitted_pictures[0].corners[3].x == 120.0F);
}

}

}
