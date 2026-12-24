#include "core/afp_pose.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <numbers>

using Catch::Approx;
using dilemma::afp_pose::lerp;
using dilemma::afp_pose::Pose;

namespace {

constexpr float half = 0.5F;
constexpr float diagonal = std::numbers::sqrt2_v<float> * half;
constexpr float exact = 0.0001F;

Pose flat(const dilemma::afp_math::Matrix& matrix)
{
    Pose pose;
    pose.matrix = matrix;
    pose.has_matrix3d = true;
    pose.matrix3d = dilemma::afp_pose::identity_matrix;
    pose.matrix3d[0] = matrix[0];
    pose.matrix3d[1] = matrix[1];
    pose.matrix3d[4] = matrix[2];
    pose.matrix3d[5] = matrix[3];
    return pose;
}

using LinearPart = std::array<float, 4>;

bool near(const LinearPart& part, const LinearPart& expected)
{
    return std::ranges::equal(
        part, expected, [](float value, float wanted) { return value == Approx(wanted).margin(exact); });
}

void check_linear_part(const Pose& pose, const LinearPart& expected)
{
    CHECK(near({pose.matrix[0], pose.matrix[1], pose.matrix[2], pose.matrix[3]}, expected));
    CHECK(near({pose.matrix3d[0], pose.matrix3d[1], pose.matrix3d[4], pose.matrix3d[5]}, expected));
}

}

TEST_CASE("an interpolated pose moves the anchor depth between the two poses")
{
    Pose from;
    from.anchor_z = 10.0f;
    Pose to;
    to.anchor_z = 30.0f;
    CHECK(lerp(from, to, 0.5f).anchor_z == 20.0f);
    CHECK(lerp(from, to, 0.25f).anchor_z == 15.0f);
}

TEST_CASE("a clip that turns is halfway through its turn at its full size", "[afp_pose]")
{
    const Pose upright = flat({1.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F});
    const Pose quarter_turn = flat({0.0F, 1.0F, -1.0F, 0.0F, 0.0F, 0.0F});
    check_linear_part(lerp(upright, quarter_turn, half), {diagonal, diagonal, -diagonal, diagonal});
    check_linear_part(lerp(quarter_turn, upright, half), {diagonal, diagonal, -diagonal, diagonal});
}

TEST_CASE("a clip that turns and grows is halfway through both", "[afp_pose]")
{
    const Pose small = flat({1.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F});
    const Pose large = flat({0.0F, 3.0F, -3.0F, 0.0F, 0.0F, 0.0F});
    check_linear_part(lerp(small, large, half), {2 * diagonal, 2 * diagonal, -2 * diagonal, 2 * diagonal});
}

TEST_CASE("a clip spinning past its edge is edge-on halfway", "[afp_pose]")
{
    const Pose before = flat({0.25F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F});
    const Pose after = flat({-0.25F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F});
    check_linear_part(lerp(before, after, half), {0.0F, 0.0F, 0.0F, 1.0F});
}

TEST_CASE("a clip that only moves or scales keeps its exact shape", "[afp_pose]")
{
    const Pose before = flat({1.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F});
    const Pose after = flat({3.0F, 0.0F, 0.0F, 2.0F, 10.0F, 0.0F});
    const Pose halfway = lerp(before, after, half);
    CHECK(halfway.matrix == dilemma::afp_math::Matrix{2.0F, 0.0F, 0.0F, 1.5F, 5.0F, 0.0F});
}

TEST_CASE("a picture flipped upside down between two frames keeps its direction halfway", "[afp_pose]")
{
    const Pose before = flat({-1.0F, 0.0F, 0.0F, -0.95F, 71.65F, 90.5F});
    const Pose after = flat({1.0F, 0.0F, 0.0F, 0.92F, 75.4F, 99.4F});
    const Pose halfway = lerp(before, after, half);
    check_linear_part(halfway, {-1.0F, 0.0F, 0.0F, -0.935F});
    CHECK(halfway.matrix[4] == Approx(73.525F));
    CHECK(halfway.matrix[5] == Approx(94.95F));
}

TEST_CASE("a flip with a small turn makes half of that turn halfway", "[afp_pose]")
{
    const Pose before = flat({-1.0F, 0.0F, 0.0F, -1.0F, 0.0F, 0.0F});
    const Pose after = flat({0.8660254F, 0.5F, -0.5F, 0.8660254F, 0.0F, 0.0F});
    check_linear_part(lerp(before, after, half), {-0.9659258F, -0.2588190F, 0.2588190F, -0.9659258F});
}

TEST_CASE("a clip spinning fast is halfway through its turn", "[afp_pose]")
{
    const Pose before = flat({1.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F});
    const Pose after = flat({-0.5F, 0.8660254F, -0.8660254F, -0.5F, 0.0F, 0.0F});
    check_linear_part(lerp(before, after, half), {0.5F, 0.8660254F, -0.8660254F, 0.5F});
}
