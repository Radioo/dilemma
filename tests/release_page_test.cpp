#include "core/release_page.h"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <utility>
#include <vector>

using dilemma::NoteLine;
using dilemma::Release;
using dilemma::ReleaseVersion;
using dilemma::release_page::Fit;
using dilemma::release_page::release_count;
using dilemma::release_page::release_list;
using dilemma::release_page::Text;
using dilemma::release_page::Tone;
using dilemma::release_page::width_of;

namespace {

Fit ten_pixel_font(int glyphs = 10000)
{
    Fit fit;
    fit.widths.fill(10);
    fit.glyphs = glyphs;
    return fit;
}

Release release(int patch, std::vector<NoteLine> notes)
{
    return {.version = ReleaseVersion{0, 0, patch}, .date = "2027-01-16", .notes = std::move(notes)};
}

}

TEST_CASE("a text is as wide as its characters")
{
    Fit fit = ten_pixel_font();
    fit.widths['i'] = 4;

    CHECK(width_of("hi", fit.widths) == 14);
}

TEST_CASE("the release count is worded for one and for many")
{
    CHECK(release_count(1) == "1 NEW RELEASE");
    CHECK(release_count(12) == "12 NEW RELEASES");
}

TEST_CASE("a release is its version, its date at the right edge and its notes")
{
    const std::vector<Release> releases{
        release(6, {{0, false, "Intro"}, {0, true, "one"}, {1, true, "two"}}), release(5, {})};

    CHECK(release_list(releases, ten_pixel_font())
        == std::vector<Text>{
            {32, 176, Tone::cyan, "0.0.6"},
            {588, 176, Tone::grey, "2027-01-16"},
            {46, 202, Tone::white, "Intro"},
            {46, 224, Tone::white, "-"},
            {66, 224, Tone::white, "one"},
            {66, 246, Tone::white, "-"},
            {86, 246, Tone::white, "two"},
            {32, 288, Tone::cyan, "0.0.5"},
            {588, 288, Tone::grey, "2027-01-16"},
        });
}

TEST_CASE("a larger screen has longer lines and room for more of them")
{
    Fit fit = ten_pixel_font();
    fit.area = {.right_x = 1048, .bottom_y = 1780};
    const std::string note(90, 'a');
    const std::vector<Release> releases{release(6, std::vector<NoteLine>(70, {0, false, note}))};

    const std::vector<Text> texts = release_list(releases, fit);

    REQUIRE(texts.size() == 72);
    CHECK(texts.at(1) == Text{948, 176, Tone::grey, "2027-01-16"});
    CHECK(texts.back() == Text{46, 1720, Tone::white, note});
}

TEST_CASE("a long note wraps between words and stays under its own text")
{
    const std::string first(40, 'a');
    const std::string second(30, 'b');
    const std::vector<Release> releases{release(5, {{0, true, first + " " + second}})};

    const std::vector<Text> texts = release_list(releases, ten_pixel_font());

    REQUIRE(texts.size() == 5);
    CHECK(texts[3] == Text{66, 202, Tone::white, first});
    CHECK(texts[4] == Text{66, 224, Tone::white, second});
}

TEST_CASE("a word wider than the screen is cut at the edge")
{
    const std::vector<Release> releases{release(5, {{0, false, std::string(70, 'a')}})};

    const std::vector<Text> texts = release_list(releases, ten_pixel_font());

    REQUIRE(texts.size() == 4);
    CHECK(texts[2].characters == std::string(64, 'a'));
    CHECK(texts[3].characters == std::string(6, 'a'));
}

TEST_CASE("releases that do not fit the screen are counted under the list")
{
    const std::vector<NoteLine> notes(15, {0, false, "note"});
    const std::vector<Release> releases{release(9, notes), release(8, notes), release(7, notes), release(6, notes)};

    const std::vector<Text> texts = release_list(releases, ten_pixel_font());

    REQUIRE_FALSE(texts.empty());
    CHECK(texts.back() == Text{32, 928, Tone::grey, "AND 2 OLDER RELEASES ON GITHUB"});
}

TEST_CASE("releases the game has no glyphs left for are counted under the list")
{
    const std::vector<Release> releases{
        release(9, {{0, false, "a b"}}), release(8, {{0, false, "abc"}}), release(7, {{0, false, "abc"}})};

    const std::vector<Text> texts = release_list(releases, ten_pixel_font(75));

    REQUIRE_FALSE(texts.empty());
    CHECK(texts.back() == Text{32, 312, Tone::grey, "AND 1 OLDER RELEASE ON GITHUB"});
}

TEST_CASE("notes of the newest release that do not fit are cut")
{
    const std::vector<Release> releases{release(9, std::vector<NoteLine>(60, {0, false, "note"})), release(8, {})};

    const std::vector<Text> texts = release_list(releases, ten_pixel_font());

    REQUIRE_FALSE(texts.empty());
    CHECK(texts.back() == Text{32, 1124, Tone::grey, "MORE ON GITHUB"});
    CHECK(texts.size() == 2 + 41 + 1);
}
