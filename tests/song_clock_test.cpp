#include "core/song_clock.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace {

constexpr std::int64_t frequency = 10'000'000;
constexpr double rate = 44100.0;
constexpr std::int64_t start = 1'000'000'000;
constexpr double lead = 1.0 / 60.0;
constexpr std::size_t block_frames = 880;

std::int64_t qpc_of(double frames)
{
    return std::llround(frames * static_cast<double>(frequency) / rate);
}

}

TEST_CASE("the first block starts at the sample the clock says is audible then")
{
    dilemma::SongClock clock(frequency, rate);
    clock.arm(start, lead);

    CHECK(clock.block_start(start + frequency / 2, block_frames) == 22050 + 735);
    CHECK(clock.report().first_frame == 22050 + 735);
}

TEST_CASE("a song whose clock zero is still ahead starts before its first sample")
{
    dilemma::SongClock clock(frequency, rate);
    clock.arm(start, lead);

    CHECK(clock.block_start(start - frequency / 10, block_frames) == -4410 + 735);
}

TEST_CASE("a device running exactly on the clock plays blocks back to back")
{
    dilemma::SongClock clock(frequency, rate);
    clock.arm(start, 0.0);
    const std::int64_t first = clock.block_start(start, block_frames);
    for (std::size_t block = 1; block < 2000; ++block) {
        CHECK(clock.block_start(start + qpc_of(static_cast<double>(block_frames * block)), block_frames)
            == first + static_cast<std::int64_t>(block_frames * block));
    }
    CHECK(clock.report().nudges == 0);
    CHECK(clock.report().resyncs == 0);
}

TEST_CASE("drift between the device and the clock is corrected one frame at a time")
{
    dilemma::SongClock clock(frequency, rate);
    clock.arm(start, 0.0);
    constexpr double clock_ahead_of_device = 1.001;
    std::int64_t worst_late = 0;
    for (std::size_t block = 0; block < 3000; ++block) {
        const double audible_frames = static_cast<double>(block_frames * block) * clock_ahead_of_device;
        const std::int64_t frame = clock.block_start(start + qpc_of(audible_frames), block_frames);
        if (block > 500) {
            worst_late = std::max(worst_late, std::llabs(std::llround(audible_frames) - frame));
        }
    }
    CHECK(clock.report().resyncs == 0);
    CHECK(clock.report().nudges > 2000);
    CHECK(worst_late < 80);
}

TEST_CASE("a jump of more than 12 ms snaps straight to the clock")
{
    dilemma::SongClock clock(frequency, rate);
    clock.arm(start, 0.0);
    static_cast<void>(clock.block_start(start, block_frames));
    const std::int64_t late = start + qpc_of(static_cast<double>(block_frames)) + frequency / 20;

    CHECK(clock.block_start(late, block_frames) == static_cast<std::int64_t>(block_frames) + 2205);
    CHECK(clock.report().resyncs == 1);
}

TEST_CASE("arming again starts a new song report")
{
    dilemma::SongClock clock(frequency, rate);
    clock.arm(start, 0.0);
    static_cast<void>(clock.block_start(start, block_frames));
    clock.arm(start + frequency, 0.0);

    CHECK(clock.armed());
    CHECK(clock.report().blocks == 0);
    CHECK(clock.block_start(start + frequency, block_frames) == 0);
}
