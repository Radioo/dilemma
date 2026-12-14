#include "features/resumed_tasks.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("a task resumed after a frame's first update first runs at the next frame start")
{
    using dilemma::resumed_tasks::first_update;
    CHECK(first_update(100) == 102);
    CHECK(first_update(0) == 2);
}

TEST_CASE("a task resumed after a frame's last update first runs at the frame start after the next one")
{
    using dilemma::resumed_tasks::first_update;
    CHECK(first_update(101) == 104);
    CHECK(first_update(1) == 4);
}

TEST_CASE("a resumed task is held until its first update, which is reported once, and runs freely after it")
{
    using dilemma::resumed_tasks::take_turn;
    using dilemma::resumed_tasks::Turn;
    dilemma::resumed_tasks::note_resume(4, 100);
    CHECK(take_turn(4, 101) == Turn::held);
    CHECK(take_turn(4, 102) == Turn::first);
    CHECK(take_turn(4, 103) == Turn::free);
}

TEST_CASE("a task that was never resumed runs freely")
{
    CHECK(dilemma::resumed_tasks::take_turn(9, 0) == dilemma::resumed_tasks::Turn::free);
}
