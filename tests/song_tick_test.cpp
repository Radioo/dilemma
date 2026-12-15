#include "core/song_tick.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>

using dilemma::song_tick::next_frame;
using dilemma::song_tick::next_target;
using dilemma::song_tick::next_update;
using dilemma::song_tick::Progress;
using dilemma::song_tick::Rules;

namespace {

constexpr Rules waits_for_first_tick{.hold_ahead = 5, .behind_frames = 10, .far_behind = 3, .starts_at_zero = false};
constexpr Rules starts_at_target_zero{.hold_ahead = 3, .behind_frames = 60, .far_behind = 2, .starts_at_zero = true};

struct Stall {
    int from;
    int frames;
};

constexpr Stall no_stall{.from = 400, .frames = 0};

std::int32_t song_position(const Stall& stall, int frame)
{
    const bool stalled = frame >= stall.from && frame < stall.from + stall.frames;
    return frame - 7 + (stalled ? 2 * (frame - stall.from) : 0);
}

std::int32_t shown_tick(const Progress& doubled)
{
    return doubled.tick >> 1;
}

int frames_with_another_tick(const Rules& rules, const Stall& stall)
{
    int different = 0;
    Progress unmodified{.tick = -1, .behind = 0};
    Progress doubled{.tick = -1, .behind = 0};
    for (int frame = 0; frame < 400; ++frame) {
        const std::int32_t position = song_position(stall, frame);
        unmodified = next_frame(rules, unmodified, position);
        const Progress first = next_update(rules, doubled, 2 * position, true);
        doubled = next_update(rules, first, 2 * position + 1, false);
        const bool same = shown_tick(first) == unmodified.tick && shown_tick(doubled) == unmodified.tick;
        different += same ? 0 : 1;
    }
    return different;
}

}

TEST_CASE("the song clock starts on the frame the unmodified game starts it")
{
    Progress progress{.tick = -1, .behind = 0};
    progress = next_update(waits_for_first_tick, progress, 0, true);
    progress = next_update(waits_for_first_tick, progress, 1, false);
    CHECK(progress.tick == -1);
    progress = next_update(waits_for_first_tick, progress, 2, true);
    CHECK(progress.tick == 0);
    progress = next_update(waits_for_first_tick, progress, 3, false);
    CHECK(progress.tick == 1);
}

TEST_CASE("a clock whose song has reached its first position waits at tick zero")
{
    CHECK(next_frame(starts_at_target_zero, {.tick = -1, .behind = 0}, 0).tick == 0);
    CHECK(next_frame(starts_at_target_zero, {.tick = -1, .behind = 0}, -1).tick == -1);
    CHECK(next_frame(waits_for_first_tick, {.tick = -1, .behind = 0}, 0).tick == -1);
}

TEST_CASE("the song clock shows the unmodified game's tick on every frame, also after a stall")
{
    const Stall long_stall{.from = 100, .frames = 12};
    const Stall short_stall{.from = 100, .frames = 3};
    CHECK(frames_with_another_tick(waits_for_first_tick, no_stall) == 0);
    CHECK(frames_with_another_tick(waits_for_first_tick, long_stall) == 0);
    CHECK(frames_with_another_tick(starts_at_target_zero, no_stall) == 0);
    CHECK(frames_with_another_tick(starts_at_target_zero, short_stall) == 0);
}

TEST_CASE("a clock too far ahead stands still")
{
    Progress progress{.tick = 21, .behind = 0};
    progress = next_update(waits_for_first_tick, progress, 12, true);
    CHECK(progress.tick == 21);
    progress = next_update(waits_for_first_tick, progress, 13, false);
    CHECK(progress.tick == 21);
    progress = next_update(waits_for_first_tick, progress, 14, true);
    CHECK(progress.tick == 22);
}

TEST_CASE("the target follows the sound and counts frames once the music has ended")
{
    CHECK(next_target(-1, 5000) == -1);
    CHECK(next_target(0, 0) == 6);
    CHECK(next_target(6, 100) == 18);
    CHECK(next_target(120, 1100) == 138);
    CHECK(next_target(122, 1100) == 138);
    CHECK(next_target(16932, 141310) == 16964);
    CHECK(next_target(16970, 0) == 16972);
    CHECK(next_target(122, 10) == 124);
    CHECK(next_target(120, 10) == 8);
}
