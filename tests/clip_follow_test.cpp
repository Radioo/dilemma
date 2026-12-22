#include "core/clip_follow.h"

#include <catch2/catch_test_macros.hpp>

#include <bit>

using dilemma::clip_follow::faded_percent;
using dilemma::clip_follow::Followed;
using dilemma::clip_follow::keep_later_changes;
using dilemma::clip_follow::moved_along;
using dilemma::clip_follow::placed_on;
using dilemma::clip_follow::Placement;
using dilemma::clip_follow::trail_words;
using dilemma::clip_follow::trailing;
using dilemma::clip_follow::without_shape;
using dilemma::clip_follow::WordKind;

namespace {

constexpr Placement frame{
    .position{100.0F, 50.0F}, .anchor{8.0F, 4.0F}, .scale{1.0F, 1.0F}, .color{1.0F, 1.0F, 1.0F, 0.5F}};
constexpr Placement halfway{
    .position{103.0F, 48.0F}, .anchor{8.0F, 4.0F}, .scale{1.5F, 2.0F}, .color{1.0F, 1.0F, 1.0F, 0.75F}};

}

TEST_CASE("a sprite on a clip takes whole pixels like the game does", "[clip_follow]")
{
    const Placement clip{
        .position{10.5F, -3.7F}, .anchor{4.9F, -2.9F}, .scale{0.5F, 2.0F}, .color{0.1F, 0.2F, 0.3F, 0.4F}};
    const Placement placed = placed_on(clip, {5, -7});
    CHECK(placed.position == std::array{16.0F, -10.0F});
    CHECK(placed.anchor == std::array{4.0F, -2.0F});
    CHECK(placed.scale == clip.scale);
    CHECK(placed.color == clip.color);
}

TEST_CASE("a sprite left where the clip put it moves to the halfway pose", "[clip_follow]")
{
    CHECK(moved_along(frame, {.frame = frame, .halfway = halfway}) == halfway);
}

TEST_CASE("changes the game made after placing a sprite are kept", "[clip_follow]")
{
    Placement shown = frame;
    shown.position = {110.0F, 50.0F};
    shown.anchor = {20.0F, 4.0F};
    shown.scale = {0.5F, 3.0F};
    shown.color = {0.25F, 1.0F, 1.0F, 0.25F};
    const Placement moved = moved_along(shown, {.frame = frame, .halfway = halfway, .restyled_after = true});
    CHECK(moved.position == std::array{113.0F, 48.0F});
    CHECK(moved.anchor == std::array{20.0F, 4.0F});
    CHECK(moved.scale == std::array{0.75F, 6.0F});
    CHECK(moved.color == std::array{0.25F, 1.0F, 1.0F, 0.375F});
}

TEST_CASE("a sprite on a clip that fades in from nothing appears with it", "[clip_follow]")
{
    Placement hidden = frame;
    hidden.color[3] = 0.0F;
    const Followed fading{.frame = hidden, .halfway = halfway};
    CHECK(moved_along(hidden, fading).color[3] == halfway.color[3]);
}

TEST_CASE("a sprite the game styles after placing it stays hidden while its own opacity is unknown", "[clip_follow]")
{
    Placement hidden = frame;
    hidden.color[3] = 0.0F;
    const Followed fading{.frame = hidden, .halfway = halfway, .restyled_after = true};
    CHECK(moved_along(hidden, fading).color[3] == 0.0F);
}

TEST_CASE("a sign placed by position and opacity alone ignores the size and tint of its clip", "[clip_follow]")
{
    const Placement clip{
        .position{3.0F, 4.0F}, .anchor{5.0F, 6.0F}, .scale{0.5F, 2.0F}, .color{0.1F, 0.2F, 0.3F, 0.4F}};
    CHECK(without_shape(clip) == Placement{.position{3.0F, 4.0F}, .scale{1.0F, 1.0F}, .color{1.0F, 1.0F, 1.0F, 0.4F}});
}

TEST_CASE("padded zeros fade in whole percents of the digits' clip", "[clip_follow]")
{
    CHECK(faded_percent(1.0F, 30) == 30);
    CHECK(faded_percent(0.999F, 100) == 99);
    CHECK(faded_percent(0.5F, 25) == 12);
    CHECK(faded_percent(0.0F, 30) == 0);
}

TEST_CASE("a text keeps the fields the game changed after the text placed itself", "[clip_follow]")
{
    constexpr std::array<std::uint32_t, 4> placed{100, 50, 1, 7};
    constexpr std::array<std::uint32_t, 4> squeezed_by_game{100, 50, 9, 7};
    std::array<std::uint32_t, 4> placed_halfway{103, 48, 1, 8};
    keep_later_changes(placed_halfway, {.frame = placed, .shown = squeezed_by_game});
    CHECK(placed_halfway == std::array<std::uint32_t, 4>{103, 48, 9, 8});
}

TEST_CASE("a sprite placed before its clip moved is halfway through its own step", "[clip_follow]")
{
    Placement frame_end = frame;
    frame_end.position = {136.0F, 47.0F};
    frame_end.color[3] = 0.75F;
    Placement clip_halfway = frame_end;
    clip_halfway.position = {137.0F, 47.0F};
    const Placement shown = trailing(clip_halfway, frame, frame_end);
    CHECK(shown.position == std::array{119.0F, 48.0F});
    CHECK(shown.color[3] == 0.625F);
    CHECK(shown.scale == frame.scale);
}

TEST_CASE("a sprite placed after its clip moved follows the clip", "[clip_follow]")
{
    CHECK(trailing(halfway, frame, frame) == halfway);
}

TEST_CASE("a text placed before its layer moved trails half a step behind it", "[clip_follow]")
{
    constexpr auto bits = [](float value) { return std::bit_cast<std::uint32_t>(value); };
    constexpr std::array kinds{
        WordKind::whole, WordKind::whole, WordKind::real, WordKind::whole_real, WordKind::kept, WordKind::whole};
    constexpr std::array<std::uint32_t, 6> placed{643, 290, bits(0.5F), bits(40.0F), 1, 7};
    constexpr std::array<std::uint32_t, 6> placed_at_frame_end{593, 290, bits(1.0F), bits(45.0F), 0, 7};
    std::array<std::uint32_t, 6> placed_halfway{593, 291, bits(1.0F), bits(45.0F), 0, 9};
    trail_words(placed_halfway, {.frame = placed, .frame_end = placed_at_frame_end, .kinds = kinds});
    CHECK(placed_halfway == std::array<std::uint32_t, 6>{618, 291, bits(0.75F), bits(42.0F), 0, 9});
}
