#include "sub_screen/slide_cue.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("a slider dragged for a second sounds as often as SDVX 7 lets it, once 30 ms of the sound have played")
{
    dilemma::sub_screen::SlideCue cue;
    CHECK(cue.due());
    int sounds = 0;
    for (int update = 0; update < 120; ++update) {
        cue.count_update();
        sounds += static_cast<int>(cue.due());
    }
    CHECK(sounds == 30);
}
