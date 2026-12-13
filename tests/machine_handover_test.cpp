#include "features/machine_handover.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("a change requested on a frame's first update takes effect on the next frame's first update")
{
    using dilemma::machine_handover::handover_update;
    CHECK(handover_update(100) == 102);
    CHECK(handover_update(0) == 2);
}

TEST_CASE("a change requested on a frame's second update waits for the frame after the next")
{
    using dilemma::machine_handover::handover_update;
    CHECK(handover_update(101) == 104);
    CHECK(handover_update(1) == 4);
}

TEST_CASE("frames start on even updates")
{
    using dilemma::machine_handover::frame_start;
    CHECK(frame_start(0));
    CHECK_FALSE(frame_start(1));
    CHECK(frame_start(102));
}

TEST_CASE("a machine run again on the update of its own request takes the change at once")
{
    using dilemma::machine_handover::handover_waits;
    CHECK_FALSE(handover_waits(100, 102, 100));
    CHECK(handover_waits(100, 102, 101));
    CHECK_FALSE(handover_waits(100, 102, 102));
}

TEST_CASE("a change set from outside takes effect at the next frame start, or at once on the same update")
{
    using dilemma::machine_handover::handover_waits;
    using dilemma::machine_handover::next_frame_start_after;
    CHECK(next_frame_start_after(100) == 102);
    CHECK(next_frame_start_after(101) == 102);
    CHECK_FALSE(handover_waits(101, next_frame_start_after(101), 101));
    CHECK(handover_waits(100, next_frame_start_after(100), 101));
}
