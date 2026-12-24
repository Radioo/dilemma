#include "sub_screen/main_screen_place.h"

#include <catch2/catch_test_macros.hpp>

using dilemma::sub_screen::MainScreen;
using dilemma::sub_screen::panel_point;
using dilemma::sub_screen::Point;
using dilemma::sub_screen::Turn;

namespace {

void check(const Point& at, float x, float y)
{
    CHECK(at.x == x);
    CHECK(at.y == y);
}

}

TEST_CASE("a touch on a main screen turned by 90 degrees is turned back as SDVX 7 does it")
{
    const MainScreen screen{.area = {.left = 0, .top = 0, .width = 720, .height = 1280}, .turn = Turn::quarter};

    check(panel_point(screen, {.x = 720.0F, .y = 0.0F}), 0.0F, 0.0F);
    check(panel_point(screen, {.x = 0.0F, .y = 1280.0F}), 1920.0F, 1080.0F);
    check(panel_point(screen, {.x = 540.0F, .y = 320.0F}), 480.0F, 270.0F);
}

TEST_CASE("a touch on a main screen turned the other way ends at the same place of the panel")
{
    const MainScreen screen{.area = {.left = 0, .top = 0, .width = 720, .height = 1280}, .turn = Turn::three_quarters};

    check(panel_point(screen, {.x = 0.0F, .y = 1280.0F}), 0.0F, 0.0F);
    check(panel_point(screen, {.x = 180.0F, .y = 960.0F}), 480.0F, 270.0F);
}

TEST_CASE("a main screen that is not turned or upside down keeps the direction or mirrors it")
{
    const MainScreen upright{.area = {.left = 0, .top = 0, .width = 2560, .height = 1440}};
    const MainScreen upside_down{.area = upright.area, .turn = Turn::half};

    check(panel_point(upright, {.x = 640.0F, .y = 360.0F}), 480.0F, 270.0F);
    check(panel_point(upside_down, {.x = 1920.0F, .y = 1080.0F}), 480.0F, 270.0F);
}

TEST_CASE("a main screen that does not start at zero is measured from its own corner")
{
    const MainScreen screen{.area = {.left = 1920, .top = -200, .width = 1080, .height = 1920}, .turn = Turn::quarter};

    check(panel_point(screen, {.x = 2730.0F, .y = 280.0F}), 480.0F, 270.0F);
}
