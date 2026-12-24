#include "core/key_taps.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("each tapped key is held for two polls and then released for two")
{
    dilemma::KeyTaps taps;
    taps.tap(1);
    taps.tap(1);
    CHECK(taps.held_on_next_poll() == 0x200);
    CHECK(taps.held_on_next_poll() == 0x200);
    CHECK(taps.held_on_next_poll() == 0);
    CHECK(taps.held_on_next_poll() == 0);
    CHECK(taps.held_on_next_poll() == 0x200);
    CHECK(taps.held_on_next_poll() == 0x200);
    CHECK(taps.held_on_next_poll() == 0);
    CHECK(taps.held_on_next_poll() == 0);
    CHECK(taps.held_on_next_poll() == 0);
}

TEST_CASE("a key the card reader does not have is ignored")
{
    dilemma::KeyTaps taps;
    taps.tap(12);
    taps.tap(-1);
    CHECK(taps.held_on_next_poll() == 0);
}
