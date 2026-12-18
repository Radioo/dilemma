#include "core/release_feed.h"

#include <catch2/catch_test_macros.hpp>

#include <optional>
#include <string>
#include <vector>

using dilemma::newer_releases;
using dilemma::NoteLine;
using dilemma::Release;
using dilemma::ReleaseVersion;

namespace {

constexpr ReleaseVersion installed{0, 0, 4};

std::string release(const std::string& tag, const std::string& more = {})
{
    return R"({"tag_name":")" + tag + R"(","published_at":"2027-01-16T10:20:30Z","body":"- note")" + more + "}";
}

std::vector<Release> listed(const std::string& json)
{
    const std::optional<std::vector<Release>> releases = newer_releases(json, installed);
    REQUIRE(releases.has_value());
    return releases.value_or(std::vector<Release>{});
}

}

TEST_CASE("releases newer than the installed one are listed, newest first")
{
    const std::string json
        = "[" + release("v0.0.4") + "," + release("v0.0.9") + "," + release("v0.0.3") + "," + release("v0.0.10") + "]";

    const std::vector<Release> releases = listed(json);

    REQUIRE(releases.size() == 2);
    CHECK(releases.at(0).version == ReleaseVersion{0, 0, 10});
    CHECK(releases.at(1).version == ReleaseVersion{0, 0, 9});
    CHECK(releases.at(0).date == "2027-01-16");
    CHECK(releases.at(0).notes == std::vector<NoteLine>{{0, true, "note"}});
}

TEST_CASE("drafts, prereleases and tags that are no version are not listed")
{
    const std::string json = "[" + release("v0.0.5", R"(,"draft":true)") + ","
        + release("v0.0.6", R"(,"prerelease":true)") + "," + release("nightly") + "]";

    const std::vector<Release> releases = listed(json);

    CHECK(releases.empty());
}

TEST_CASE("a release without notes is listed without lines")
{
    const std::vector<Release> releases
        = listed(R"([{"tag_name":"v0.0.5","published_at":"2027-01-16T10:20:30Z","body":null}])");

    REQUIRE(releases.size() == 1);
    CHECK(releases.at(0).notes.empty());
}

TEST_CASE("an answer that is no release list gives nothing")
{
    CHECK_FALSE(newer_releases("<html></html>", installed));
    CHECK_FALSE(newer_releases(R"({"message":"API rate limit exceeded"})", installed));
    CHECK_FALSE(newer_releases(R"([{"tag_name":5}])", installed));
}
