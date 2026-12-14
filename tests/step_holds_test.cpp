#include "features/step_holds.h"

#include <catch2/catch_test_macros.hpp>

using dilemma::step_holds::StepHolds;

TEST_CASE("a step changed on a frame's first update starts running at the next frame start")
{
    StepHolds holds;
    holds.changed(0x40, 100);
    CHECK(holds.held(0x40, 101));
    CHECK_FALSE(holds.held(0x40, 102));
    CHECK_FALSE(holds.held(0x40, 103));
}

TEST_CASE("a step changed earlier in the same update runs in that update")
{
    StepHolds holds;
    holds.changed(0x40, 100);
    CHECK_FALSE(holds.held(0x40, 100));
    CHECK_FALSE(holds.held(0x40, 101));
}

TEST_CASE("a step changed on a frame's second update runs at the next frame start")
{
    StepHolds holds;
    holds.changed(0x40, 101);
    CHECK_FALSE(holds.held(0x40, 102));
}

TEST_CASE("a step change of one owner does not hold another owner")
{
    StepHolds holds;
    holds.changed(0x40, 100);
    CHECK_FALSE(holds.held(0x80, 101));
    CHECK(holds.held(0x40, 101));
}
