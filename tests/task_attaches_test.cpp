#include "features/task_attaches.h"

#include <catch2/catch_test_macros.hpp>

using dilemma::task_attaches::Dispatch;
using dilemma::task_attaches::TaskAttaches;

TEST_CASE("a task created after a frame's first update attaches at the next frame start")
{
    TaskAttaches attaches;
    CHECK(attaches.dispatch(0x40, true, 101) == Dispatch::hold);
    CHECK(attaches.held(0x40));
    CHECK(attaches.dispatch(0x40, false, 102) == Dispatch::attach);
    CHECK_FALSE(attaches.held(0x40));
    CHECK(attaches.dispatch(0x40, false, 103) == Dispatch::run);
}

TEST_CASE("a task created after a frame's last update attaches at the frame start after the next one")
{
    TaskAttaches attaches;
    CHECK(attaches.dispatch(0x40, true, 102) == Dispatch::hold);
    CHECK(attaches.dispatch(0x40, false, 103) == Dispatch::hold);
    CHECK(attaches.held(0x40));
    CHECK(attaches.dispatch(0x40, false, 104) == Dispatch::attach);
}

TEST_CASE("a task that was not created since the last update runs")
{
    TaskAttaches attaches;
    CHECK(attaches.dispatch(0x40, false, 102) == Dispatch::run);
    CHECK_FALSE(attaches.held(0x40));
}
