#include "core/cut_rects.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <vector>

using dilemma::CutRect;

TEST_CASE("no hole leaves the whole image")
{
    CHECK(dilemma::rects_around(464, 620, {}) == std::vector<CutRect>{{0, 0, 464, 620}});
}

TEST_CASE("two holes on one row leave five pieces around them")
{
    const std::array<CutRect, 2> holes{{{110, 570, 90, 20}, {300, 570, 90, 20}}};
    CHECK(dilemma::rects_around(464, 620, holes)
        == std::vector<CutRect>{
            {0, 0, 464, 570},
            {0, 570, 110, 20},
            {200, 570, 100, 20},
            {390, 570, 74, 20},
            {0, 590, 464, 30},
        });
}

TEST_CASE("a hole at the image edge leaves no empty piece")
{
    const std::array<CutRect, 1> holes{{{0, 0, 464, 10}}};
    CHECK(dilemma::rects_around(464, 620, holes) == std::vector<CutRect>{{0, 10, 464, 610}});
}

TEST_CASE("a hole past the image is clipped to it")
{
    const std::array<CutRect, 1> holes{{{400, 600, 100, 50}}};
    CHECK(dilemma::rects_around(464, 620, holes)
        == std::vector<CutRect>{
            {0, 0, 464, 600},
            {0, 600, 400, 20},
        });
}
