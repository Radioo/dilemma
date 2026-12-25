#include "sub_screen/text.h"

#include <catch2/catch_test_macros.hpp>

namespace dilemma::sub_screen {

namespace {

Glyph letter(float width, float start, float advance)
{
    return {.picture = {.corners{
                {{.x = 0.0F, .y = 0.0F}, {.x = width, .y = 0.0F}, {.x = 0.0F, .y = 20.0F}, {.x = width, .y = 20.0F}}}},
        .start = start,
        .advance = advance};
}

}

TEST_CASE("written letters stand one advance apart around their center")
{
    const Pictures pictures
        = written({letter(14.0F, 2.0F, 10.0F), letter(14.0F, 2.0F, 10.0F)}, {.x = 62.0F, .y = 30.0F}, 100.0F);

    REQUIRE(pictures.size() == 2);
    CHECK(pictures[0].corners[0].x == 50.0F);
    CHECK(pictures[0].corners[0].y == 20.0F);
    CHECK(pictures[1].corners[0].x == 60.0F);
    CHECK(pictures[1].corners[3].x == 74.0F);
}

TEST_CASE("a name wider than its room gets narrower letters of the same height")
{
    const Pictures pictures
        = written({letter(14.0F, 2.0F, 10.0F), letter(14.0F, 2.0F, 10.0F)}, {.x = 6.0F, .y = 10.0F}, 12.0F);

    REQUIRE(pictures.size() == 2);
    CHECK(pictures[1].corners[0].x == 5.0F);
    CHECK(pictures[1].corners[3].x == 12.0F);
    CHECK(pictures[1].corners[3].y == 20.0F);
}

TEST_CASE("written letters start on whole pixels")
{
    const Pictures pictures = written({letter(15.0F, 2.0F, 11.0F)}, {.x = 20.0F, .y = 10.5F}, 100.0F);

    REQUIRE(pictures.size() == 1);
    CHECK(pictures[0].corners[0].x == 12.0F);
    CHECK(pictures[0].corners[0].y == 0.0F);
    CHECK(pictures[0].corners[3].x == 27.0F);
}

TEST_CASE("nothing written is no picture")
{
    CHECK(written({}, {.x = 20.0F, .y = 10.0F}, 100.0F).empty());
}

}
