#include "core/knob_filter.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>

namespace {

constexpr std::int64_t frame_ms = 8;
constexpr int one_count = 64;

}

TEST_CASE("a steady turn passes through unchanged")
{
    dilemma::KnobFilter filter;
    std::int64_t now = 1000;
    for (int frame = 0; frame < 20; ++frame) {
        CHECK(filter.update(now, 5 * one_count, 1) == 5 * one_count);
        now += frame_ms;
    }
}

TEST_CASE("one count of jitter per update is inside the dead zone")
{
    dilemma::KnobFilter filter;
    CHECK(filter.update(1000, one_count, 1) == 0);
    CHECK(filter.update(1008, -one_count, 1) == 0);
    CHECK(filter.update(1016, 2 * one_count, 1) == 2 * one_count);
}

TEST_CASE("the dead zone covers the same turn rate at 60 Hz updates")
{
    dilemma::KnobFilter filter;
    CHECK(filter.update(1000, 3 * one_count, 2) == 0);
    CHECK(filter.update(1016, 4 * one_count, 2) == 4 * one_count);
}

TEST_CASE("a sudden jump repeats the last stable turn")
{
    dilemma::KnobFilter filter;
    CHECK(filter.update(1000, 10 * one_count, 1) == 10 * one_count);
    CHECK(filter.update(1008, 10 * one_count, 1) == 10 * one_count);
    CHECK(filter.update(1016, 90 * one_count, 1) == 10 * one_count);
    CHECK(filter.update(1024, 90 * one_count, 1) == 90 * one_count);
}

TEST_CASE("a jump from rest is held back one update")
{
    dilemma::KnobFilter filter;
    CHECK(filter.update(1000, 0, 1) == 0);
    CHECK(filter.update(1008, 60 * one_count, 1) == 0);
    CHECK(filter.update(1016, 60 * one_count, 1) == 60 * one_count);
}

TEST_CASE("a turn of a fifth of a revolution in one update is dropped")
{
    dilemma::KnobFilter filter;
    for (std::int64_t now = 1000; now < 1200; now += frame_ms) {
        CHECK(filter.update(now, 210 * one_count, 1) == 0);
    }
}

TEST_CASE("small reverse motion right after a turn slows down is ignored")
{
    dilemma::KnobFilter filter;
    CHECK(filter.update(1000, 12 * one_count, 1) == 12 * one_count);
    CHECK(filter.update(1008, 8 * one_count, 1) == 8 * one_count);
    CHECK(filter.update(1016, -2 * one_count, 1) == 0);
    CHECK(filter.update(1200, -2 * one_count, 1) == -2 * one_count);
}
