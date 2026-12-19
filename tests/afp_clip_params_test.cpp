#include "core/afp_clip_params.h"

#include <catch2/catch_test_macros.hpp>

using dilemma::afp_clip_params::reads_bounds;
using dilemma::afp_clip_params::reads_global_pose;
using dilemma::afp_clip_params::writes_color;

TEST_CASE("the queries for where a clip is on the screen read its pose", "[afp_clip_params]")
{
    constexpr std::uint32_t global_position = 0x1008;
    constexpr std::uint32_t global_color = 0x100A;
    constexpr std::uint32_t global_matrix = 0x100F;
    constexpr std::uint32_t anchor = 0x101B;
    CHECK(reads_global_pose(global_position));
    CHECK(reads_global_pose(global_color));
    CHECK(reads_global_pose(global_matrix));
    CHECK(reads_global_pose(anchor));
}

TEST_CASE("the queries for frames, labels and text do not read its pose", "[afp_clip_params]")
{
    constexpr std::uint32_t text = 0x1009;
    constexpr std::uint32_t current_frame = 0x1010;
    constexpr std::uint32_t label_frame = 0x1012;
    CHECK_FALSE(reads_global_pose(text));
    CHECK_FALSE(reads_global_pose(current_frame));
    CHECK_FALSE(reads_global_pose(label_frame));
}

TEST_CASE("the queries for the size of a clip read its bounds", "[afp_clip_params]")
{
    constexpr std::uint32_t width = 0x1015;
    constexpr std::uint32_t height = 0x1016;
    constexpr std::uint32_t bounds = 0x1017;
    constexpr std::uint32_t anchor = 0x101B;
    CHECK(reads_bounds(width));
    CHECK(reads_bounds(height));
    CHECK(reads_bounds(bounds));
    CHECK_FALSE(reads_bounds(anchor));
}

TEST_CASE("a clip's own color and its color on the screen are both color writes", "[afp_clip_params]")
{
    constexpr std::uint32_t scale = 0x1003;
    constexpr std::uint32_t color_multiply = 0x1004;
    constexpr std::uint32_t color_add = 0x1005;
    constexpr std::uint32_t visible = 0x1007;
    constexpr std::uint32_t global_color_multiply = 0x100A;
    constexpr std::uint32_t global_color_add = 0x100B;
    CHECK(writes_color(color_multiply));
    CHECK(writes_color(color_add));
    CHECK(writes_color(global_color_multiply));
    CHECK(writes_color(global_color_add));
    CHECK_FALSE(writes_color(scale));
    CHECK_FALSE(writes_color(visible));
}
