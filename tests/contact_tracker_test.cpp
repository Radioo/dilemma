#include "sub_screen/contact_tracker.h"

#include <catch2/catch_test_macros.hpp>

#include <vector>

using dilemma::sub_screen::Contact;
using dilemma::sub_screen::ContactTracker;

TEST_CASE("a tap shorter than an update is seen down once and released on the next update")
{
    ContactTracker tracker;
    tracker.down(5, {.x = 10.0F, .y = 20.0F});
    tracker.up(5);
    const std::vector<Contact> first = tracker.take();
    REQUIRE(first.size() == 1);
    CHECK(first[0].down);
    CHECK(first[0].began);
    const std::vector<Contact> second = tracker.take();
    REQUIRE(second.size() == 1);
    CHECK_FALSE(second[0].down);
    CHECK_FALSE(second[0].began);
    CHECK(second[0].at.x == 10.0F);
    CHECK(tracker.take().empty());
}

TEST_CASE("a held contact begins once and follows its moves")
{
    ContactTracker tracker;
    tracker.down(1, {.x = 1.0F, .y = 1.0F});
    CHECK(tracker.take()[0].began);
    tracker.move(1, {.x = 7.0F, .y = 8.0F});
    const std::vector<Contact> held = tracker.take();
    REQUIRE(held.size() == 1);
    CHECK(held[0].down);
    CHECK_FALSE(held[0].began);
    CHECK(held[0].at.x == 7.0F);
    CHECK(held[0].at.y == 8.0F);
}

TEST_CASE("the same pointer pressed again is a new contact")
{
    ContactTracker tracker;
    tracker.down(1, {.x = 0.0F, .y = 0.0F});
    const std::uint32_t first = tracker.take()[0].id;
    tracker.up(1);
    tracker.down(1, {.x = 50.0F, .y = 0.0F});
    const std::vector<Contact> both = tracker.take();
    REQUIRE(both.size() == 2);
    CHECK(both[0].id == first);
    CHECK_FALSE(both[0].down);
    CHECK(both[1].id != first);
    CHECK(both[1].began);
}

TEST_CASE("moves without a press are ignored")
{
    ContactTracker tracker;
    tracker.move(1, {.x = 5.0F, .y = 5.0F});
    tracker.up(1);
    CHECK(tracker.take().empty());
}

TEST_CASE("touches that arrive on another screen are followed like the window's own")
{
    using dilemma::sub_screen::TouchStep;
    ContactTracker tracker;
    tracker.follow({{.pointer = 7, .step = TouchStep::down, .at = {.x = 10.0F, .y = 20.0F}},
        {.pointer = 7, .step = TouchStep::move, .at = {.x = 30.0F, .y = 40.0F}}});
    const std::vector<Contact> held = tracker.take();
    REQUIRE(held.size() == 1);
    CHECK(held[0].began);
    CHECK(held[0].at.x == 30.0F);
    tracker.follow({{.pointer = 7, .step = TouchStep::up, .at{}}});
    const std::vector<Contact> lifted = tracker.take();
    REQUIRE(lifted.size() == 1);
    CHECK_FALSE(lifted[0].down);
}
