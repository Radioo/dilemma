#include "core/sort_dial.h"

#include <catch2/catch_test_macros.hpp>

using dilemma::sort_dial::half_way_position;

TEST_CASE("a turning dial is drawn half of the next frame's step further")
{
    CHECK(half_way_position({.position = 8, .remainder = 16, .last_step = 4}) == 10);
    CHECK(half_way_position({.position = 7, .remainder = -16, .last_step = -4}) == 5);
}

TEST_CASE("a dial that settles on a notch keeps its last step")
{
    CHECK(half_way_position({.position = 4, .remainder = 0, .last_step = -2}) == 3);
    CHECK(half_way_position({.position = 10, .remainder = 3, .last_step = 6}) == 11);
}

TEST_CASE("a dial on a notch stays there until the next frame")
{
    CHECK(half_way_position({.position = 0, .remainder = 32, .last_step = 8}) == 0);
}

TEST_CASE("the second update never reaches another notch or another nearest category")
{
    CHECK(half_way_position({.position = 2, .remainder = -40, .last_step = -10}) == 1);
    CHECK(half_way_position({.position = 6, .remainder = 40, .last_step = 10}) == 7);
    CHECK(half_way_position({.position = 9, .remainder = -40, .last_step = -10}) == 8);
    CHECK(half_way_position({.position = 14, .remainder = 40, .last_step = 10}) == 15);
}
