#include "sub_screen/list_scroll.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

namespace dilemma::sub_screen {

namespace {

constexpr int far_end = 1000;

void drag(ListScroll& scroll, int moved_down, int updates)
{
    scroll.update({.touch = Touch::began}, far_end);
    for (int update = 0; update < updates; ++update) {
        scroll.update({.touch = Touch::inside, .moved_down = moved_down}, far_end);
    }
}

void rest(ListScroll& scroll, int updates)
{
    for (int update = 0; update < updates; ++update) {
        scroll.update({}, far_end);
    }
}

}

TEST_CASE("the list follows the finger", "[list_scroll]")
{
    ListScroll scroll;
    drag(scroll, -10, 5);
    CHECK(scroll.position() == 50);
}

TEST_CASE("a flung list runs on and slows by one each update", "[list_scroll]")
{
    ListScroll scroll;
    drag(scroll, -10, 5);
    scroll.update({.touch = Touch::released}, far_end);
    CHECK(scroll.position() == 61);
    rest(scroll, 1);
    CHECK(scroll.position() == 71);
    rest(scroll, 50);
    CHECK(scroll.position() == 116);
}

TEST_CASE("a fling takes the fastest of the last five moves", "[list_scroll]")
{
    ListScroll scroll;
    drag(scroll, -20, 1);
    scroll.update({.touch = Touch::inside, .moved_down = -2}, far_end);
    CHECK(scroll.position() == 22);
    scroll.update({.touch = Touch::released}, far_end);
    CHECK(scroll.position() == 47);
}

TEST_CASE("a touch stops a running list", "[list_scroll]")
{
    ListScroll scroll;
    drag(scroll, -10, 5);
    scroll.update({.touch = Touch::released}, far_end);
    scroll.update({.touch = Touch::began}, far_end);
    CHECK(scroll.position() == 61);
}

TEST_CASE("the list stops at both ends", "[list_scroll]")
{
    ListScroll scroll;
    drag(scroll, 30, 2);
    CHECK(scroll.position() == 0);
    drag(scroll, -600, 2);
    CHECK(scroll.position() == 1000);
}

TEST_CASE("the bar's tab shrinks with the rows down to thirty", "[list_scroll]")
{
    const auto [rows, height] = GENERATE(table<int, int>({{6, 500}, {30, 100}, {100, 30}, {166, 30}}));
    CHECK(bar_tab_height(rows) == height);
}

TEST_CASE("the bar's frames share the track between tab and place", "[list_scroll]")
{
    const BarFrames bottom = bar_frames(1.0F, 500, 530);
    CHECK(bottom.tab == 348);
    CHECK(bottom.bar == 181);
    const BarFrames middle = bar_frames(0.5F, 30, 530);
    CHECK(middle.tab == 0);
    CHECK(middle.bar == 265);
}

}
