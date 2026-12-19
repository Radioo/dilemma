#include "core/glide.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cstddef>
#include <cstdint>

using namespace dilemma;
using Catch::Matchers::WithinAbs;

namespace {

struct Panel {
    std::int32_t whole_target;
    float value;
    std::int32_t positions;
    float real_target_x;
    float real_target_y;
    float x;
    float y;
};

constexpr Glide list_glide{.value = offsetof(Panel, value),
    .target_kind = GlideTarget::whole,
    .target = offsetof(Panel, whole_target),
    .approach = {.kept_per_frame = 0.25},
    .settled = 0.01};

constexpr Glide wheel_glide{.value = offsetof(Panel, value),
    .target_kind = GlideTarget::whole,
    .target = offsetof(Panel, whole_target),
    .approach = {.kept_per_frame = 0.25},
    .settled = 0.01,
    .axes = 1,
    .wheel_positions = offsetof(Panel, positions),
    .stops_at_negative_target = true};

constexpr Glide cursor_glide{.value = offsetof(Panel, x),
    .target_kind = GlideTarget::real,
    .target = offsetof(Panel, real_target_x),
    .approach = {.kept_per_frame = 0.5, .step_limit = 10.0},
    .settled = 1.5,
    .axes = 2};

constexpr double close = 1e-5;

}

TEST_CASE("a glide rewound for the halfway pose is where one game step lands half a frame ahead", "[glide]")
{
    Panel panel{.whole_target = 10, .value = 8.0F};
    rewind_to_half_a_frame_ahead(list_glide, address_of(&panel));
    CHECK_THAT(panel.value, WithinAbs(6.0, close));
}

TEST_CASE("a glide whose rows follow a frame later steps to half a frame behind", "[glide]")
{
    Panel panel{.whole_target = 10, .value = 9.0F};
    rewind_to_half_a_frame_behind(list_glide, address_of(&panel));
    CHECK_THAT(panel.value, WithinAbs(2.0, close));
}

TEST_CASE("a glide rewound by a frame is where the game's last step started", "[glide]")
{
    Panel panel{.whole_target = 10, .value = 9.0F};
    rewind_a_frame(list_glide, address_of(&panel));
    CHECK_THAT(panel.value, WithinAbs(6.0, close));
}

TEST_CASE("a glide toward rest has its target at zero", "[glide]")
{
    constexpr Glide to_rest{.value = offsetof(Panel, value),
        .target_kind = GlideTarget::rest,
        .target = 0,
        .approach = {.kept_per_frame = 0.5},
        .settled = 0.0};
    Panel panel{.whole_target = 10, .value = -3.0F};
    rewind_a_frame(to_rest, address_of(&panel));
    CHECK_THAT(panel.value, WithinAbs(-6.0, close));
}

TEST_CASE("a wheel glide goes back past the first position to the last one", "[glide]")
{
    Panel panel{.whole_target = 1, .value = 0.5F, .positions = 20};
    rewind_a_frame(wheel_glide, address_of(&panel));
    CHECK_THAT(panel.value, WithinAbs(19.0, close));
}

TEST_CASE("a wheel without a target does not glide", "[glide]")
{
    const Panel panel{.whole_target = -1, .value = 5.0F, .positions = 20};
    CHECK_FALSE(glides(wheel_glide, address_of(&panel)));
    rewind_a_frame(wheel_glide, address_of(&panel));
    CHECK(panel.value == 5.0F);
}

TEST_CASE("a glide that may have a negative target keeps going toward it", "[glide]")
{
    const Panel panel{.whole_target = -1, .value = 5.0F};
    CHECK(glides(list_glide, address_of(&panel)));
}

TEST_CASE("a glide advanced by half a frame closes the gap by the square root of a frame's share", "[glide]")
{
    Panel panel{.whole_target = 10, .value = 8.0F};
    advance_half_a_frame(list_glide, address_of(&panel));
    CHECK_THAT(panel.value, WithinAbs(9.0, close));
}

TEST_CASE("a settled glide is not advanced", "[glide]")
{
    const Panel panel{.whole_target = 10, .value = 9.99F};
    advance_half_a_frame(list_glide, address_of(&panel));
    CHECK(panel.value == 9.99F);
}

TEST_CASE("a glide within its settling distance is left alone", "[glide]")
{
    Panel panel{.whole_target = 10, .value = 9.99F};
    CHECK_FALSE(glides(list_glide, address_of(&panel)));
    panel.value = 9.0F;
    CHECK(glides(list_glide, address_of(&panel)));
}

TEST_CASE("a glide over two axes keeps its direction and its step limit", "[glide]")
{
    Panel panel{.real_target_x = 30.0F, .real_target_y = 40.0F};
    rewind_a_frame(cursor_glide, address_of(&panel));
    CHECK_THAT(panel.x, WithinAbs(-6.0, close));
    CHECK_THAT(panel.y, WithinAbs(-8.0, close));
}
