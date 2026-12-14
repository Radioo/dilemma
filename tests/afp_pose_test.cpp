#include "core/afp_pose.h"

#include <catch2/catch_test_macros.hpp>

TEST_CASE("an interpolated pose moves the anchor depth between the two poses")
{
    dilemma::afp_pose::Pose from;
    from.anchor_z = 10.0f;
    dilemma::afp_pose::Pose to;
    to.anchor_z = 30.0f;
    CHECK(dilemma::afp_pose::lerp(from, to, 0.5f).anchor_z == 20.0f);
    CHECK(dilemma::afp_pose::lerp(from, to, 0.25f).anchor_z == 15.0f);
}
