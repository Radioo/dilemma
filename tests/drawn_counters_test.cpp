#include "features/drawn_counters.h"

#include "core/memory.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cstdint>
#include <vector>

namespace drawn_counters = dilemma::drawn_counters;

namespace {

constexpr dilemma::Field<std::int32_t> counter{0};
constexpr std::int32_t full = 100;
constexpr std::int32_t per_draw = 20;

struct Fade {
    std::int32_t percent = 0;
    std::vector<std::int32_t> drawn;
    drawn_counters::SecondDraw second_draw = drawn_counters::repeats;

    [[nodiscard]] std::uintptr_t address() const { return dilemma::address_of(this); }

    void draw()
    {
        drawn_counters::counts(address(), counter, second_draw);
        drawn.push_back(percent);
        percent = std::min(percent + per_draw, full);
    }

    void frame()
    {
        drawn_counters::start_frame();
        draw();
        drawn_counters::draw_again();
        draw();
        drawn_counters::show_frame_again();
    }
};

}

TEST_CASE("a counter in a draw function counts once in a frame that draws twice")
{
    Fade fade;
    fade.frame();
    fade.frame();
    CHECK(fade.drawn == std::vector<std::int32_t>{0, 0, 20, 20});
    CHECK(fade.percent == 40);
}

TEST_CASE("a counted fade shows the percent between two frames on the second draw")
{
    Fade fade{.second_draw = drawn_counters::halfway};
    fade.percent = 60;
    fade.frame();
    fade.frame();
    fade.frame();
    CHECK(fade.drawn == std::vector<std::int32_t>{60, 70, 80, 90, 100, 100});
    CHECK(fade.percent == full);
}

TEST_CASE("a frame that is not drawn again counts as the game does")
{
    Fade fade;
    drawn_counters::start_frame();
    fade.draw();
    drawn_counters::start_frame();
    fade.draw();
    CHECK(fade.drawn == std::vector<std::int32_t>{0, 20});
}

TEST_CASE("a counter that only the second draw reaches is left alone")
{
    Fade fade;
    drawn_counters::start_frame();
    drawn_counters::draw_again();
    fade.draw();
    drawn_counters::show_frame_again();
    CHECK(fade.percent == per_draw);
}

TEST_CASE("a freed counter is not written")
{
    Fade fade;
    drawn_counters::start_frame();
    fade.draw();
    drawn_counters::forget_freed(fade.address(), sizeof(Fade));
    drawn_counters::draw_again();
    fade.percent = 5;
    drawn_counters::show_frame_again();
    CHECK(fade.percent == 5);
}
