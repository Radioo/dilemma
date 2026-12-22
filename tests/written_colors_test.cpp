#include "core/written_colors.h"

#include <catch2/catch_test_macros.hpp>

using dilemma::ColorWrite;
using dilemma::PoseUse;
using dilemma::WrittenColors;

namespace {

constexpr std::uint32_t digit = 7;
constexpr dilemma::afp_pose::ColorTransform faded{1.0F, 1.0F, 1.0F, 0.25F};

}

TEST_CASE("a color the game wrote while moving is held for the whole frame", "[written_colors]")
{
    WrittenColors colors;
    colors.start_frame();
    colors.written(digit, faded);
    colors.start_drawing();
    colors.start_second_update();
    CHECK(colors.choose(digit, PoseUse::shown_on_screen).held);
    CHECK(colors.choose(digit, PoseUse::measured_by_game).held);
    CHECK_FALSE(colors.choose(digit, PoseUse::measured_by_game).from);
}

TEST_CASE("a color written while drawing is shown held and measured as it was before", "[written_colors]")
{
    WrittenColors colors;
    colors.start_frame();
    colors.start_drawing();
    colors.written(digit, faded);
    colors.written(digit, {});
    colors.start_second_update();
    const WrittenColors::Choice shown = colors.choose(digit, PoseUse::shown_on_screen);
    CHECK(shown.held);
    CHECK_FALSE(shown.from);
    const WrittenColors::Choice measured = colors.choose(digit, PoseUse::measured_by_game);
    CHECK_FALSE(measured.held);
    REQUIRE(measured.from);
    CHECK(*measured.from == WrittenColors::PlacedColor{faded});
}

TEST_CASE("a color written again on the second update is measured as written", "[written_colors]")
{
    WrittenColors colors;
    colors.start_frame();
    colors.start_drawing();
    colors.written(digit, faded);
    colors.start_second_update();
    colors.written(digit, {});
    const WrittenColors::Choice measured = colors.choose(digit, PoseUse::measured_by_game);
    CHECK(measured.held);
    CHECK_FALSE(measured.from);
}

TEST_CASE("a color nobody wrote this frame follows its timeline", "[written_colors]")
{
    WrittenColors colors;
    colors.start_frame();
    colors.written(digit, faded);
    colors.start_frame();
    CHECK_FALSE(colors.choose(digit, PoseUse::shown_on_screen).held);
    CHECK_FALSE(colors.choose(digit, PoseUse::measured_by_game).from);
}

TEST_CASE("a tinted clip keeps its tint and fades with its timeline", "[written_colors]")
{
    WrittenColors colors;
    colors.start_frame();
    colors.written(digit, faded, ColorWrite::tint);
    colors.start_drawing();
    colors.start_second_update();
    CHECK(colors.choose(digit, PoseUse::shown_on_screen).held);
    CHECK(colors.choose(digit, PoseUse::shown_on_screen).opacity_follows);
    CHECK(colors.choose(digit, PoseUse::measured_by_game).opacity_follows);
}

TEST_CASE("a whole color written over a tint stops fading", "[written_colors]")
{
    WrittenColors colors;
    colors.start_frame();
    colors.written(digit, faded, ColorWrite::tint);
    colors.written(digit, faded);
    CHECK_FALSE(colors.choose(digit, PoseUse::shown_on_screen).opacity_follows);
}
