#include "core/output_pairs.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <array>
#include <cstdint>
#include <tuple>

using Catch::Approx;
using dilemma::output_pairs::PairGains;

TEST_CASE("an amp attenuation is a gain in decibels and 96 is silence")
{
    const auto [attenuation, gain] = GENERATE(table<std::uint8_t, float>(
        {{std::uint8_t{0}, 1.0f}, {std::uint8_t{6}, 0.501187f}, {std::uint8_t{20}, 0.1f}, {std::uint8_t{40}, 0.01f},
            {std::uint8_t{95}, 0.0000177828f}, {std::uint8_t{96}, 0.0f}, {std::uint8_t{255}, 0.0f}}));

    CHECK(dilemma::output_pairs::gains({.sound = attenuation, .headphone = 96, .external = 96, .woofer = 96})[0]
        == Approx(gain));
}

TEST_CASE("the pairs carry the speakers, the woofer, the headphones and the speakers again")
{
    const PairGains gains = dilemma::output_pairs::gains({.sound = 20, .headphone = 40, .external = 0, .woofer = 0});

    CHECK(gains[0] == Approx(0.1f));
    CHECK(gains[1] == Approx(1.0f));
    CHECK(gains[2] == Approx(0.01f));
    CHECK(gains[3] == Approx(0.1f));
}

TEST_CASE("every pair plays the left sample on its even output and the right sample on its odd output")
{
    constexpr std::array stereo{0.5f, -0.25f, 0.125f, 1.0f};
    constexpr PairGains gains{1.0f, 0.5f, 0.0f, 2.0f};

    CHECK(dilemma::output_pairs::sample({.samples = stereo}, 0, 0, gains) == 0.5f);
    CHECK(dilemma::output_pairs::sample({.samples = stereo}, 0, 1, gains) == -0.25f);
    CHECK(dilemma::output_pairs::sample({.samples = stereo}, 0, 2, gains) == 0.25f);
    CHECK(dilemma::output_pairs::sample({.samples = stereo}, 0, 3, gains) == -0.125f);
    CHECK(dilemma::output_pairs::sample({.samples = stereo}, 0, 5, gains) == 0.0f);
    CHECK(dilemma::output_pairs::sample({.samples = stereo}, 1, 6, gains) == 0.25f);
    CHECK(dilemma::output_pairs::sample({.samples = stereo}, 1, 7, gains) == 2.0f);
}

TEST_CASE("the mix is limited to full scale before the volume, as the amp's input is")
{
    constexpr std::array stereo{3.0f, -3.0f};
    constexpr PairGains gains{0.5f, 0.5f, 0.5f, 0.5f};

    CHECK(dilemma::output_pairs::sample({.samples = stereo}, 0, 0, gains) == 0.5f);
    CHECK(dilemma::output_pairs::sample({.samples = stereo}, 0, 1, gains) == -0.5f);
}

TEST_CASE("eight outputs are opened only when they are asked for and the driver has them")
{
    const auto [wanted, available, opened] = GENERATE(table<int, long, int>(
        {{2, 2, 2}, {2, 8, 2}, {8, 8, 8}, {8, 10, 8}, {8, 6, 2}, {8, 2, 2}, {8, 1, 0}, {2, 0, 0}}));

    CHECK(dilemma::output_pairs::outputs_to_open(wanted, available) == opened);
}

TEST_CASE("a mix with separate woofer and headphone channels repeats only the speakers")
{
    constexpr std::array six{0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f};
    constexpr PairGains gains{1.0f, 1.0f, 1.0f, 1.0f};
    const dilemma::output_pairs::Mix mix{.samples = six, .channels = 6};

    CHECK(dilemma::output_pairs::sample(mix, 0, 1, gains) == 0.2f);
    CHECK(dilemma::output_pairs::sample(mix, 0, 2, gains) == 0.3f);
    CHECK(dilemma::output_pairs::sample(mix, 0, 5, gains) == 0.6f);
    CHECK(dilemma::output_pairs::sample(mix, 0, 6, gains) == 0.1f);
    CHECK(dilemma::output_pairs::sample(mix, 0, 7, gains) == 0.2f);
}
