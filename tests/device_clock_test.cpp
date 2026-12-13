#include "core/device_clock.h"

#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <random>

namespace {

constexpr std::int64_t frequency = 10'000'000;
constexpr double rate = 44100.0;
constexpr std::size_t block_frames = 880;
constexpr double qpc_per_block = static_cast<double>(block_frames) * static_cast<double>(frequency) / rate;
constexpr std::int64_t start = 5'000'000'000;
constexpr std::int64_t two_milliseconds = frequency / 500;

std::int64_t true_start(std::size_t block, double device_speed = 1.0)
{
    return start + std::llround(static_cast<double>(block) * qpc_per_block / device_speed);
}

}

TEST_CASE("callbacks right on time give the callback times back")
{
    dilemma::DeviceClock clock(frequency, rate);
    for (std::size_t block = 0; block < 500; ++block) {
        CHECK(std::llabs(clock.block_started(true_start(block), block_frames) - true_start(block)) <= 1);
    }
}

TEST_CASE("randomly late callbacks still give smooth block times")
{
    dilemma::DeviceClock clock(frequency, rate);
    std::mt19937 random(7);
    std::uniform_int_distribution<std::int64_t> late(0, frequency * 25 / 1000);
    std::int64_t worst = 0;
    for (std::size_t block = 0; block < 3000; ++block) {
        const std::int64_t estimate = clock.block_started(true_start(block) + late(random), block_frames);
        if (block >= dilemma::DeviceClock::window_blocks) {
            worst = std::max(worst, std::llabs(estimate - true_start(block)));
        }
    }
    CHECK(worst < two_milliseconds);
}

TEST_CASE("callbacks arriving in pairs are placed on the device timeline")
{
    dilemma::DeviceClock clock(frequency, rate);
    std::int64_t worst = 0;
    for (std::size_t block = 0; block < 1000; ++block) {
        const std::size_t pair_end = block | 1;
        const std::int64_t estimate
            = clock.block_started(true_start(pair_end) + static_cast<std::int64_t>(block & 1), block_frames);
        if (block >= 2) {
            worst = std::max(worst, std::llabs(estimate - true_start(block)));
        }
    }
    CHECK(worst <= 1);
}

TEST_CASE("a device running slow is followed within the window")
{
    dilemma::DeviceClock clock(frequency, rate);
    constexpr double device_speed = 0.9999;
    std::mt19937 random(11);
    std::uniform_int_distribution<std::int64_t> late(0, frequency * 10 / 1000);
    std::int64_t worst = 0;
    for (std::size_t block = 0; block < 5000; ++block) {
        const std::int64_t truth = true_start(block, device_speed);
        const std::int64_t estimate = clock.block_started(truth + late(random), block_frames);
        if (block >= dilemma::DeviceClock::window_blocks) {
            worst = std::max(worst, std::llabs(estimate - truth));
        }
    }
    CHECK(worst < two_milliseconds);
}
