#include "sub_screen/song_search.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>
#include <catch2/matchers/catch_matchers_floating_point.hpp>

#include <cstddef>
#include <string_view>
#include <vector>

namespace dilemma::sub_screen {

using Catch::Matchers::WithinAbs;

namespace {

constexpr float close_enough = 0.0001F;

Song song(std::size_t id, const wchar_t* title, const wchar_t* title_reading)
{
    return {.id = id, .title = title, .title_reading = title_reading};
}

}

TEST_CASE("a word scores its share of the reading, twice at the start", "[song_search]")
{
    const auto [word, reading, score] = GENERATE(table<std::wstring_view, std::wstring_view, float>({
        {L"あ", L"ｱﾙﾋﾞ", 0.4F},
        {L"る", L"ｱﾙﾋﾞ", 0.2F},
        {L"び", L"ｱﾙﾋﾞ", 0.33333F},
        {L"か", L"ｱﾙﾋﾞ", 0.0F},
        {L"", L"ｱﾙﾋﾞ", 0.0F},
    }));
    CHECK_THAT(reading_score(word, reading), WithinAbs(score, close_enough));
}

TEST_CASE("a word is found in a name in either case and either kana", "[song_search]")
{
    const auto [word, name, score] = GENERATE(table<std::wstring_view, std::wstring_view, float>({
        {L"ABC", L"abcdef", 0.66667F},
        {L"DEF", L"ABCDEF", 0.33333F},
        {L"あ", L"アイ", 0.66667F},
        {L"桜", L"夜桜", 0.33333F},
        {L"Z", L"ABCDEF", 0.0F},
    }));
    CHECK_THAT(name_score(word, name), WithinAbs(score, close_enough));
}

TEST_CASE("a single narrow letter skips the wide letters before it", "[song_search]")
{
    CHECK_THAT(name_score(L"A", L"桜A"), WithinAbs(0.5F, close_enough));
}

TEST_CASE("songs come out best score first, then by reading", "[song_search]")
{
    const Songs songs{song(1, L"RAY LONG NAME", L"ﾚｲﾛﾝｸﾞ"), song(2, L"RAYB", L"ﾚｲﾋﾞ"), song(3, L"RAYA", L"ﾚｲｱ"),
        song(4, L"OTHER", L"ｱｻﾞｰ")};
    CHECK(find_songs(songs, L"RAY") == std::vector<std::size_t>{2, 1, 0});
}

TEST_CASE("every word has to be in the song", "[song_search]")
{
    const Songs songs{song(1, L"BLUE RAIN", L"ﾌﾞﾙｰﾚｲﾝ"), song(2, L"BLUE SKY", L"ﾌﾞﾙｰｽｶｲ")};
    CHECK(find_songs(songs, L"BLUE RAIN") == std::vector<std::size_t>{0});
}

TEST_CASE("charts that cannot be played are left out, and songs without any", "[song]")
{
    Song half_open = song(1, L"RAY", L"ﾚｲ");
    half_open.charts[0] = Chart{.level_image = "open"};
    half_open.charts[2] = Chart{.level_image = "locked"};
    Song closed = song(2, L"BLUE", L"ﾌﾞﾙｰ");
    closed.charts[0] = Chart{.level_image = "locked"};
    PlayableCharts playable;
    playable[0].set(1);
    playable[2].set(2);
    const Songs open = with_playable_charts({half_open, closed}, playable);
    REQUIRE(open.size() == 1);
    CHECK(open[0].id == 1);
    CHECK(open[0].charts[0].has_value());
    CHECK_FALSE(open[0].charts[2].has_value());
}

TEST_CASE("no words find no songs", "[song_search]")
{
    const Songs songs{song(1, L"BLUE", L"ﾌﾞﾙｰ")};
    CHECK(find_songs(songs, L"").empty());
}

TEST_CASE("a missing chart gives way to the next easier one, then to a harder one", "[song]")
{
    Song own = song(1, L"BLUE", L"ﾌﾞﾙｰ");
    own.charts[1] = Chart{.level_image = "easier"};
    own.charts[3] = Chart{.level_image = "harder"};
    const auto [difficulty, level] = GENERATE(table<std::size_t, std::string_view>({
        {0, "easier"},
        {1, "easier"},
        {2, "easier"},
        {3, "harder"},
        {9, "harder"},
    }));
    const Chart* chart = nearest_chart(own, difficulty);
    REQUIRE(chart != nullptr);
    CHECK(chart->level_image == level);
}

TEST_CASE("a song without charts has no nearest one", "[song]")
{
    CHECK(nearest_chart(song(1, L"BLUE", L"ﾌﾞﾙｰ"), 0) == nullptr);
}

}
