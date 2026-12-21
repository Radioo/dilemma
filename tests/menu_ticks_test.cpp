#include "core/menu_ticks.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <cstdlib>

namespace {

constexpr std::int64_t frame_ms = 25;
constexpr int start_position = 500;

struct Knob {
    dilemma::MenuTickFilter filter;
    std::int64_t now = 1000;
    int position = start_position;

    Knob()
    {
        static_cast<void>(filter.update(now, position));
        static_cast<void>(filter.update(now += frame_ms, position));
    }

    int turn(int counts)
    {
        position = (position + counts + 1024) % 1024;
        now += frame_ms;
        return filter.update(now, position);
    }
};

}

TEST_CASE("a new direction counts only after it lasts five 120 Hz frames")
{
    Knob knob;
    CHECK(knob.turn(10) == 0);
    CHECK(knob.turn(10) == 0);
    CHECK(knob.turn(10) == 10);
    CHECK(knob.turn(10) == 10);
}

TEST_CASE("a short spring back after a turn is dropped")
{
    Knob knob;
    for (int frame = 0; frame < 6; ++frame) {
        static_cast<void>(knob.turn(20));
    }
    CHECK(knob.turn(-8) == 0);
    CHECK(knob.turn(0) == 0);
    CHECK(knob.turn(0) == 0);
}

TEST_CASE("one or two counts of jitter never reach the output")
{
    Knob knob;
    for (int frame = 0; frame < 40; ++frame) {
        CHECK(knob.turn(frame % 2 == 0 ? 2 : -2) == 0);
    }
}

TEST_CASE("a change of 170 counts or more in one update is a glitch")
{
    Knob knob;
    CHECK(knob.turn(10) == 0);
    CHECK(knob.turn(10) == 0);
    CHECK(knob.turn(10) == 10);
    CHECK(knob.turn(200) == 0);
}

TEST_CASE("the counter steps once per 85 counts and keeps the rest")
{
    dilemma::MenuTickCounter counter(85);
    CHECK(counter.update(80, 1) == 0);
    CHECK(counter.update(10, 1) == 1);
    CHECK(counter.update(80, 1) == 1);
    CHECK(counter.update(-90, 1) == -1);
}

namespace {

int idle_ticks(dilemma::MenuTickCounter& counter, int updates, int frames_per_update)
{
    int ticks = 0;
    for (int update = 0; update < updates; ++update) {
        ticks += std::abs(counter.update(0, frames_per_update));
    }
    return ticks;
}

}

TEST_CASE("the counter forgets its rest after a second without motion")
{
    dilemma::MenuTickCounter counter(85);
    CHECK(counter.update(80, 1) == 0);
    CHECK(idle_ticks(counter, 119, 1) == 0);
    CHECK(counter.update(10, 1) == 1);
    CHECK(counter.update(70, 1) == 0);
    CHECK(idle_ticks(counter, 60, 2) == 0);
    CHECK(counter.update(10, 2) == 0);
}

TEST_CASE("fast turns move the music wheel further")
{
    CHECK(dilemma::accelerated_ticks(1) == 1);
    CHECK(dilemma::accelerated_ticks(-1) == -1);
    CHECK(dilemma::accelerated_ticks(2) == 3);
    CHECK(dilemma::accelerated_ticks(3) == 4);
    CHECK(dilemma::accelerated_ticks(-3) == -4);
    CHECK(dilemma::accelerated_ticks(4) == 8);
}

TEST_CASE("a knob pad's counts per tick name its tick size")
{
    CHECK(dilemma::tick_size_of(85) == dilemma::TickSize::degrees30);
    CHECK(dilemma::tick_size_of(128) == dilemma::TickSize::degrees45);
    CHECK(dilemma::tick_size_of(170) == dilemma::TickSize::degrees60);
}

TEST_CASE("each tick size counts the turn of its own angle")
{
    CHECK(dilemma::counts_per_tick(dilemma::TickSize::degrees30) == 85);
    CHECK(dilemma::counts_per_tick(dilemma::TickSize::degrees45) == 128);
    CHECK(dilemma::counts_per_tick(dilemma::TickSize::degrees60) == 170);
}
