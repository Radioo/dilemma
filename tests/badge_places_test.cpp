#include "sub_screen/badge_places.h"

#include <catch2/catch_test_macros.hpp>

namespace dilemma::sub_screen {

namespace {

TEST_CASE("badges stand as far apart downwards as sideways", "[badge_places]")
{
    const std::vector<Point> places = badge_places(
        4, {.width = 100.0F, .height = 30.0F}, {.middle = {.x = 800.0F, .y = 75.0F}, .columns = 2, .gap = 14.0F});
    CHECK(places
        == std::vector<Point>{{.x = 743.0F, .y = 53.0F}, {.x = 857.0F, .y = 53.0F}, {.x = 743.0F, .y = 97.0F},
            {.x = 857.0F, .y = 97.0F}});
}

TEST_CASE("a single line of badges stands on the middle", "[badge_places]")
{
    const std::vector<Point> places = badge_places(
        1, {.width = 100.0F, .height = 30.0F}, {.middle = {.x = 800.0F, .y = 75.0F}, .columns = 2, .gap = 14.0F});
    CHECK(places == std::vector<Point>{{.x = 743.0F, .y = 75.0F}});
}

TEST_CASE("no badges take no places", "[badge_places]")
{
    CHECK(badge_places(0, {.width = 100.0F, .height = 30.0F}, {.columns = 2, .gap = 14.0F}).empty());
}

}

}
