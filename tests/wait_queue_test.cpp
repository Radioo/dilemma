#include "core/wait_queue.h"

#include <catch2/catch_test_macros.hpp>

#include <thread>

namespace dilemma {

namespace {

TEST_CASE("items come out in the order they went in", "[wait_queue]")
{
    WaitQueue<int> queue;
    queue.add(1);
    queue.add(2);
    CHECK(queue.wait_for_next() == 1);
    CHECK(queue.wait_for_next() == 2);
}

TEST_CASE("an empty queue waits for the next item", "[wait_queue]")
{
    WaitQueue<int> queue;
    const std::jthread adds([&] { queue.add(3); });
    CHECK(queue.wait_for_next() == 3);
}

}

}
