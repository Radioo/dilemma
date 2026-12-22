#include "core/menu_poses.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <optional>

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

TEST_CASE("a bonus row slides in and fades in as its frames run out", "[menu_poses]")
{
    constexpr double farthest = 1000.0;
    CHECK(menu_poses::entering_row(10, farthest) == menu_poses::RowPose{.distance = 110, .opacity_percent = 60});
    CHECK(menu_poses::entering_row(9.5, farthest) == menu_poses::RowPose{.distance = 104, .opacity_percent = 62});
    CHECK(menu_poses::entering_row(0.5, farthest) == menu_poses::RowPose{.distance = 5, .opacity_percent = 98});
    CHECK(menu_poses::entering_row(60, farthest) == menu_poses::RowPose{.distance = 660, .opacity_percent = 0});
}

TEST_CASE("a bonus row waits off the screen and rests at its place", "[menu_poses]")
{
    constexpr double farthest = 1000.0;
    CHECK(menu_poses::entering_row(120, farthest) == menu_poses::entering_row(100, farthest));
    CHECK(menu_poses::entering_row(0, farthest) == menu_poses::RowPose{.distance = 0, .opacity_percent = 100});
    CHECK(menu_poses::entering_row(-30, farthest) == menu_poses::entering_row(0, farthest));
}

TEST_CASE("a turned page of appeal cards dips to 30 percent and comes back", "[menu_poses]")
{
    CHECK(menu_poses::turned_page_percent(0) == 100);
    CHECK(menu_poses::turned_page_percent(1) == 86);
    CHECK(menu_poses::turned_page_percent(1.5) == 79);
    CHECK(menu_poses::turned_page_percent(5) == 30);
    CHECK(menu_poses::turned_page_percent(5.5) == 33);
    CHECK(menu_poses::turned_page_percent(15) == 100);
    CHECK(menu_poses::turned_page_percent(99999) == 100);
}

TEST_CASE("a map marker grows as it enters and while selected, and shrinks back", "[menu_poses]")
{
    using enum menu_poses::MarkerUse;
    CHECK(menu_poses::marker_size_step(70, entering) == 5);
    CHECK(menu_poses::marker_size_step(80, entering) == 0);
    CHECK(menu_poses::marker_size_step(75, selected) == 5);
    CHECK(menu_poses::marker_size_step(100, selected) == 0);
    CHECK(menu_poses::marker_size_step(80, resting) == -5);
    CHECK(menu_poses::marker_size_step(75, resting) == 0);
}

TEST_CASE("the loading panel rises half a step and stops at its rest", "[menu_poses]")
{
    constexpr menu_poses::RisingPanel panel{.rest_y = 680, .per_frame = 30.0};
    CHECK(menu_poses::rising_panel_halfway(1280, panel) == 1265);
    CHECK(menu_poses::rising_panel_halfway(690, panel) == 680);
    CHECK_FALSE(menu_poses::rising_panel_halfway(680, panel).has_value());
}

namespace {

std::optional<int> sliding_panel_at(int y, int target)
{
    return menu_poses::sliding_panel_halfway(
        {.y = y, .target = target, .per_frame = 40, .lowest = -500, .highest = 189});
}

}

TEST_CASE("a sliding panel moves half a step towards its target", "[menu_poses]")
{
    CHECK(sliding_panel_at(-300, 189) == -280);
    CHECK(sliding_panel_at(-300, -500) == -320);
    CHECK(sliding_panel_at(179, 189) == 184);
}

TEST_CASE("a sliding panel stops at its ends", "[menu_poses]")
{
    CHECK_FALSE(sliding_panel_at(189, 189).has_value());
    CHECK_FALSE(sliding_panel_at(-500, -500).has_value());
    CHECK_FALSE(sliding_panel_at(210, 189).has_value());
}

TEST_CASE("a cursor far from its target walks half of its step", "[menu_poses]")
{
    CHECK(menu_poses::walking_cursor_halfway(
              {.shown{100, 200}, .target{400, 600}, .target_halfway{400, 600}, .pixels_per_frame = 90.0})
        == menu_poses::Point{127, 236});
}

TEST_CASE("a cursor one step from its target goes half of what is left", "[menu_poses]")
{
    CHECK(menu_poses::walking_cursor_halfway(
              {.shown{100, 200}, .target{140, 180}, .target_halfway{140, 180}, .pixels_per_frame = 90.0})
        == menu_poses::Point{120, 190});
}

TEST_CASE("a cursor on its target follows the target", "[menu_poses]")
{
    CHECK(menu_poses::walking_cursor_halfway(
              {.shown{205, 947}, .target{205, 947}, .target_halfway{202, 950}, .pixels_per_frame = 90.0})
        == menu_poses::Point{202, 950});
}

TEST_CASE("a braking panel goes half of its next step", "[menu_poses]")
{
    CHECK(menu_poses::braking_panel_halfway({.shown{100, 50}, .target{200, 50}, .speed = 20.0})
        == menu_poses::Point{110, 50});
}

TEST_CASE("a braking panel that reaches its target next frame goes half of what is left", "[menu_poses]")
{
    CHECK(menu_poses::braking_panel_halfway({.shown{190, 50}, .target{200, 50}, .speed = 20.0})
        == menu_poses::Point{195, 50});
    CHECK(menu_poses::braking_panel_halfway({.shown{196, 50}, .target{200, 50}, .speed = 1.2})
        == menu_poses::Point{198, 50});
}

TEST_CASE("a braking panel on its target stays", "[menu_poses]")
{
    CHECK(menu_poses::braking_panel_halfway({.shown{200, 50}, .target{200, 50}, .speed = 0.0})
        == menu_poses::Point{200, 50});
}
