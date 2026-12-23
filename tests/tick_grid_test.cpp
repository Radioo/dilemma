#include "core/tick_grid.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>

namespace {

constexpr std::int64_t frequency = 10'000'000;
constexpr std::int64_t tick = frequency / 60;
constexpr std::int64_t start = 5'000'000;

}

TEST_CASE("each 60 Hz tick is drawn twice, half a tick apart")
{
    dilemma::TickGrid grid;
    grid.start_tick(start, tick, frequency);

    CHECK(grid.renders() == 2);
    CHECK_FALSE(grid.final_render());
    CHECK(grid.display_time() == start + tick / 2);

    grid.start_render(1);
    CHECK(grid.final_render());
    CHECK(grid.display_time() == start + 2 * (tick / 2));
}

TEST_CASE("the game's half-rate mode is drawn four times per tick")
{
    dilemma::TickGrid grid;
    grid.start_tick(start, 2 * tick, frequency);
    CHECK(grid.renders() == 4);
    CHECK(grid.picture_period() == 83333);
}

TEST_CASE("the menu limiter's 59.799 Hz tick is drawn twice")
{
    dilemma::TickGrid grid;
    grid.start_tick(start, static_cast<std::int64_t>(frequency / 59.799), frequency);
    CHECK(grid.renders() == 2);
}

TEST_CASE("a tick shorter than a 120 Hz frame is still drawn once")
{
    dilemma::TickGrid grid;
    grid.start_tick(start, frequency / 300, frequency);
    CHECK(grid.renders() == 1);
    CHECK(grid.final_render());
}

TEST_CASE("before the first tick every render counts as the final one")
{
    const dilemma::TickGrid grid;
    CHECK(grid.final_render());
}

TEST_CASE("finishing a tick leaves the last render current")
{
    dilemma::TickGrid grid;
    grid.start_tick(start, tick, frequency);
    grid.finish_tick();
    CHECK(grid.final_render());
    CHECK(grid.display_time() == start + 2 * (tick / 2));
}

TEST_CASE("ticks stay on the grid when the game starts one late")
{
    dilemma::TickGrid grid;
    grid.start_tick(start, tick, frequency);
    grid.start_tick(start + tick + tick / 3, tick, frequency);
    CHECK(grid.display_time() == start + tick + tick / 2);
}

TEST_CASE("the grid restarts after a stall of more than the resync window")
{
    dilemma::TickGrid grid;
    grid.start_tick(start, tick, frequency);
    const std::int64_t after_stall = start + tick + (dilemma::TickGrid::resync_ticks + 1) * tick;
    grid.start_tick(after_stall, tick, frequency);
    CHECK(grid.display_time() == after_stall + tick / 2);
}

TEST_CASE("a render more than one slot late is not presented")
{
    dilemma::TickGrid grid;
    grid.start_tick(start, tick, frequency);
    const std::int64_t display = grid.display_time();
    CHECK_FALSE(grid.too_late_to_present(display + tick / 2));
    CHECK(grid.too_late_to_present(display + tick / 2 + 1));
}

TEST_CASE("sliding the grid moves this picture and every later one")
{
    dilemma::TickGrid grid;
    grid.start_tick(start, tick, frequency);
    grid.slide(1000);
    CHECK(grid.display_time() == start + 1000 + tick / 2);
    grid.start_tick(start + tick, tick, frequency);
    CHECK(grid.display_time() == start + 1000 + tick + tick / 2);
}
