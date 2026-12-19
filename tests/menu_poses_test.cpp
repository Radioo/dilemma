#include "core/menu_poses.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cmath>

using namespace dilemma;
using Catch::Matchers::WithinAbs;

namespace {

constexpr double close = 1e-6;

}

TEST_CASE("a halved gap is shown halfway at the square root of one half", "[menu_poses]")
{
    CHECK(menu_poses::halfway_through_next_halving(100, 0) == 30);
    CHECK(menu_poses::halfway_through_next_halving(0, 100) == 70);
}

TEST_CASE("a gap the game no longer halves has no halfway pose", "[menu_poses]")
{
    CHECK_FALSE(menu_poses::halfway_through_next_halving(5, 4).has_value());
    CHECK_FALSE(menu_poses::halfway_through_next_halving(4, 5).has_value());
    CHECK_FALSE(menu_poses::halfway_through_next_halving(4, 4).has_value());
    CHECK(menu_poses::halfway_through_next_halving(6, 4).has_value());
}

TEST_CASE("two halfway wheel steps bring an item as far as one game step", "[menu_poses]")
{
    const double past = 0.4;
    const double place = 2.0 - past;
    const double halfway = menu_poses::wheel_place_halfway(place, past);
    const double whole = menu_poses::wheel_place_halfway(halfway, 2.0 - halfway);
    CHECK(halfway > place);
    CHECK_THAT(whole, WithinAbs(2.0 - past / 2.0, close));
}

TEST_CASE("a wheel item is placed as the game places it", "[menu_poses]")
{
    const menu_poses::WheelPose middle = menu_poses::wheel_pose(0.0);
    CHECK(middle.x == 300);
    CHECK(middle.y == 220);
    CHECK_THAT(middle.opacity, WithinAbs(0.8, close));
    const menu_poses::WheelPose above = menu_poses::wheel_pose(-1.5);
    CHECK(above.x == 255);
    CHECK(above.y == 139);
    CHECK_THAT(above.opacity, WithinAbs(0.3, close));
}

TEST_CASE("an eased slide is at its middle after half its frames", "[menu_poses]")
{
    CHECK_THAT(menu_poses::eased_share(5.0, 10.0), WithinAbs(0.5, close));
    CHECK_THAT(menu_poses::eased_share(10.0, 10.0), WithinAbs(1.0 / (1.0 + std::exp(-3.0)), close));
}

TEST_CASE("the announcement strip only slides in the last second of an announcement", "[menu_poses]")
{
    CHECK_FALSE(menu_poses::strip_halfway(0).has_value());
    CHECK_FALSE(menu_poses::strip_halfway(239).has_value());
    CHECK(menu_poses::strip_halfway(240).has_value());
    CHECK(menu_poses::strip_halfway(298).has_value());
    CHECK_FALSE(menu_poses::strip_halfway(299).has_value());
    CHECK_FALSE(menu_poses::strip_halfway(300).has_value());
    CHECK(menu_poses::strip_halfway(540).has_value());
}

TEST_CASE("the strip's two announcements move together half a frame ahead", "[menu_poses]")
{
    const menu_poses::StripOffsets offsets = menu_poses::strip_halfway(240).value_or(menu_poses::StripOffsets{});
    const double kept = std::pow(0.001, 0.5 / 60.0);
    CHECK_THAT(offsets.entering, WithinAbs(std::floor(800.0 * kept), close));
    CHECK_THAT(offsets.leaving, WithinAbs(std::floor(-800.0 * (1.0 - kept)), close));
}

TEST_CASE("a map marker spreads from the middle of its page over ten frames", "[menu_poses]")
{
    CHECK(menu_poses::marker_offset(0, 255) == 0);
    CHECK(menu_poses::marker_offset(1, 255) == 25);
    CHECK(menu_poses::marker_offset(1, -255) == -25);
    CHECK(menu_poses::marker_offset(10, -255) == -255);
}

TEST_CASE("a map page that turns by a step scrolls, one that changes sides jumps", "[menu_poses]")
{
    CHECK(menu_poses::page_scrolls(0, 0));
    CHECK(menu_poses::page_scrolls(0, -48));
    CHECK(menu_poses::page_scrolls(671, 720));
    CHECK_FALSE(menu_poses::page_scrolls(-672, 720));
    CHECK_FALSE(menu_poses::page_scrolls(720, 0));
}
