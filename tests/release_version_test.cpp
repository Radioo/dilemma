#include "core/release_version.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <optional>
#include <string>

using dilemma::parse_release_version;
using dilemma::ReleaseVersion;

TEST_CASE("a version is read from a release tag and from a build between releases")
{
    const auto [text, expected] = GENERATE(table<std::string, ReleaseVersion>({
        {"v0.0.5", {0, 0, 5}},
        {"0.0.4", {0, 0, 4}},
        {"0.0.4-7-gecd3cd2-dirty", {0, 0, 4}},
        {"v12.34.56", {12, 34, 56}},
    }));

    CHECK(parse_release_version(text) == expected);
}

TEST_CASE("text that is no version gives nothing")
{
    const std::string text = GENERATE("", "unknown", "ecd3cd2", "v1.2", "v1.2.x", "1..3", "nightly-1.2.3");

    CHECK(parse_release_version(text) == std::nullopt);
}

TEST_CASE("versions are compared as numbers")
{
    CHECK(ReleaseVersion{0, 0, 10} > ReleaseVersion{0, 0, 9});
    CHECK(ReleaseVersion{0, 1, 0} > ReleaseVersion{0, 0, 99});
    CHECK(ReleaseVersion{1, 0, 0} > ReleaseVersion{0, 99, 99});
}
