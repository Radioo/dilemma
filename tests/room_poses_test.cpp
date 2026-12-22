#include "core/room_poses.h"

#include <catch2/catch_test_macros.hpp>

#include <optional>

namespace room_poses = dilemma::room_poses;

TEST_CASE("a card of the row goes half of its step", "[room_poses]")
{
    CHECK(room_poses::row_card_halfway({.shown = 520,
              .rest = 500,
              .destination = 660,
              .scale = 0.625F,
              .rest_scale = 0.5F,
              .destination_scale = 1.5F})
        == room_poses::CardPose{530, 0.6875F});
}

TEST_CASE("a card that arrives next frame goes half of what is left", "[room_poses]")
{
    CHECK(room_poses::row_card_halfway({.shown = 654,
              .rest = 500,
              .destination = 660,
              .scale = 1.25F,
              .rest_scale = 0.5F,
              .destination_scale = 1.5F})
        == room_poses::CardPose{657, 1.375F});
}

TEST_CASE("a resting card of the row is left alone", "[room_poses]")
{
    CHECK(room_poses::row_card_halfway({.shown = 500,
              .rest = 500,
              .destination = 500,
              .scale = 0.5F,
              .rest_scale = 0.5F,
              .destination_scale = 0.5F})
        == std::nullopt);
}

TEST_CASE("the floors slide half of their next step", "[room_poses]")
{
    CHECK(room_poses::slide_offset_halfway({.speed = 90, .offset = -290}) == -245);
    CHECK(room_poses::slide_offset_halfway({.speed = -40, .offset = 120}) == 100);
}

TEST_CASE("floors that come to rest next frame slide half of what is left", "[room_poses]")
{
    CHECK(room_poses::slide_offset_halfway({.speed = -4, .offset = 13}) == 7);
}

TEST_CASE("resting floors stay", "[room_poses]")
{
    CHECK(room_poses::slide_offset_halfway({.speed = 0, .offset = 0}) == 0);
}

TEST_CASE("the scroll mark follows the selected floor", "[room_poses]")
{
    CHECK(room_poses::scroll_frame({.row = 0, .rows = 4}, 0) == 30);
    CHECK(room_poses::scroll_frame({.row = 2, .rows = 4}, 0) == 135);
    CHECK(room_poses::scroll_frame({.row = 2, .rows = 4}, 190) == 108);
}
