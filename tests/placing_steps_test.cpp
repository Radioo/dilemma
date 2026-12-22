#include "features/placing_steps.h"

#include "core/memory.h"

#include <catch2/catch_test_macros.hpp>

#include <cstddef>
#include <cstdint>

namespace placing_steps = dilemma::placing_steps;

namespace {

struct Text {
    placing_steps::PlacedWords words{};
    std::uint32_t clip_x = 0;
    int times_placed = 0;

    [[nodiscard]] std::uintptr_t address() const { return dilemma::address_of(this); }

    void place()
    {
        words[0] = clip_x;
        ++times_placed;
        placing_steps::frame_placed(address());
    }

    void place_in_frame(std::uint32_t x)
    {
        clip_x = x;
        placing_steps::record({.object = address(),
            .place = [this] { place(); },
            .placed = dilemma::Field<placing_steps::PlacedWords>{offsetof(Text, words)},
            .kinds = &placing_steps::text_kinds});
        place();
    }
};

}

TEST_CASE("a text on a clip follows the clip half a frame ahead and comes back")
{
    Text text;
    placing_steps::start_frame();
    text.place_in_frame(100);
    placing_steps::frame_displayed();

    text.clip_x = 104;
    placing_steps::show_half_a_frame_ahead();
    CHECK(text.words[0] == 104);

    placing_steps::show_frame_again();
    CHECK(text.words[0] == 100);
}

TEST_CASE("a text that a replayed menu step has placed is not placed again")
{
    Text text;
    placing_steps::start_frame();
    text.place_in_frame(100);
    placing_steps::frame_displayed();
    const int placed_before = text.times_placed;

    text.words[0] = 104;
    text.clip_x = 108;
    placing_steps::motion_placed(text.address());
    placing_steps::show_half_a_frame_ahead();

    CHECK(text.times_placed == placed_before);
    CHECK(text.words[0] == 104);
}

TEST_CASE("a text whose memory the game has freed is left alone")
{
    Text text;
    placing_steps::start_frame();
    text.place_in_frame(100);
    placing_steps::forget_freed(text.address(), sizeof(Text));
    const int placed_before = text.times_placed;

    placing_steps::frame_displayed();
    placing_steps::show_half_a_frame_ahead();

    CHECK(text.times_placed == placed_before);
}

TEST_CASE("a width that a replayed menu step measures for a new title stays")
{
    constexpr std::size_t own_width = 7;
    Text text;
    text.words[own_width] = 240;
    placing_steps::start_frame();
    text.place_in_frame(100);
    placing_steps::frame_displayed();

    text.words[0] = 104;
    text.words[own_width] = 145;
    placing_steps::motion_placed(text.address());
    placing_steps::show_half_a_frame_ahead();
    CHECK(text.words[own_width] == 145);

    placing_steps::show_frame_again();
    CHECK(text.words[0] == 100);
    CHECK(text.words[own_width] == 145);
}

TEST_CASE("a width measured after the text was placed in the frame is not put back over a newer one")
{
    constexpr std::size_t own_width = 7;
    Text text;
    placing_steps::start_frame();
    text.place_in_frame(100);
    text.words[own_width] = 240;
    placing_steps::frame_displayed();

    text.words[own_width] = 145;
    placing_steps::motion_placed(text.address());
    placing_steps::show_half_a_frame_ahead();
    placing_steps::show_frame_again();

    CHECK(text.words[own_width] == 145);
}
