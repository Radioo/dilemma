#include "core/lobby_songs.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <tuple>

namespace {

constexpr std::array<std::uint32_t, 5> sorted_songs{4, 2, 0, 3, 1};
constexpr std::array<std::uint8_t, 5> lobbies_on_songs_1_and_3{0, 1, 0, 1, 0};

}

TEST_CASE("no position is found when no song has a lobby")
{
    constexpr std::array<std::uint8_t, 5> no_lobbies{};

    CHECK(dilemma::next_lobby_position(sorted_songs, no_lobbies, 0) == std::nullopt);
}

TEST_CASE("the next song with a lobby is found in the order of the list, wrapping at its end")
{
    const auto [cursor, expected] = GENERATE(table<std::size_t, std::size_t>({
        {0, 3},
        {1, 3},
        {3, 4},
        {4, 3},
    }));

    CHECK(dilemma::next_lobby_position(sorted_songs, lobbies_on_songs_1_and_3, cursor) == expected);
}

TEST_CASE("a lone lobby under the cursor keeps the cursor where it is")
{
    constexpr std::array<std::uint32_t, 3> songs{0, 1, 2};
    constexpr std::array<std::uint8_t, 3> lobby_on_song_1{0, 1, 0};

    CHECK(dilemma::next_lobby_position(songs, lobby_on_song_1, 1) == std::size_t{1});
}

TEST_CASE("a song past the end of the lobby flags has no lobby")
{
    constexpr std::array<std::uint32_t, 2> songs{0, 7};
    constexpr std::array<std::uint8_t, 2> no_lobbies{};

    CHECK(dilemma::next_lobby_position(songs, no_lobbies, 0) == std::nullopt);
}

TEST_CASE("an empty list has no song with a lobby")
{
    CHECK(dilemma::next_lobby_position({}, lobbies_on_songs_1_and_3, 0) == std::nullopt);
}
