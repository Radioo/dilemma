#include "core/lobby_songs.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <tuple>
#include <variant>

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

TEST_CASE("the jump stays in the list while it has a lobby ahead of the cursor")
{
    constexpr std::array<std::uint32_t, 2> lobby_songs{9, 3};

    const dilemma::LobbyTarget target = dilemma::next_lobby(sorted_songs, 0, lobby_songs);

    CHECK(std::get<dilemma::LobbyInList>(target).position == 3);
}

TEST_CASE("the jump wraps in the list when the cursor is not on a lobby")
{
    constexpr std::array<std::uint32_t, 2> lobby_songs{9, 2};

    const dilemma::LobbyTarget target = dilemma::next_lobby(sorted_songs, 3, lobby_songs);

    CHECK(std::get<dilemma::LobbyInList>(target).position == 1);
}

TEST_CASE("the jump leaves the list after its last lobby when another song has one")
{
    constexpr std::array<std::uint32_t, 3> lobby_songs{2, 3, 9};

    const dilemma::LobbyTarget target = dilemma::next_lobby(sorted_songs, 3, lobby_songs);

    CHECK(std::get<dilemma::LobbyElsewhere>(target).song == 9);
}

TEST_CASE("the jump goes around the list when every lobby is in it")
{
    constexpr std::array<std::uint32_t, 2> lobby_songs{2, 3};

    const dilemma::LobbyTarget target = dilemma::next_lobby(sorted_songs, 3, lobby_songs);

    CHECK(std::get<dilemma::LobbyInList>(target).position == 1);
}

TEST_CASE("the jump leaves a list without lobbies")
{
    constexpr std::array<std::uint32_t, 1> lobby_songs{9};

    CHECK(std::get<dilemma::LobbyElsewhere>(dilemma::next_lobby(sorted_songs, 2, lobby_songs)).song == 9);
    CHECK(std::get<dilemma::LobbyElsewhere>(dilemma::next_lobby({}, std::nullopt, lobby_songs)).song == 9);
}

TEST_CASE("the jump starts at the first song when the list has no cursor")
{
    constexpr std::array<std::uint32_t, 2> lobby_songs{4, 3};

    const dilemma::LobbyTarget target = dilemma::next_lobby(sorted_songs, std::nullopt, lobby_songs);

    CHECK(std::get<dilemma::LobbyInList>(target).position == 0);
}

TEST_CASE("there is no jump without lobbies")
{
    CHECK(std::holds_alternative<std::monostate>(dilemma::next_lobby(sorted_songs, 0, {})));
}

TEST_CASE("a song is listed on the wanted difficulty or the next lower playable one, wrapping to the highest")
{
    constexpr dilemma::PlayableDifficulties no_fourth{true, true, true, false};
    constexpr dilemma::PlayableDifficulties only_third{false, false, true, false};

    CHECK(dilemma::listed_difficulty(1, no_fourth) == 1);
    CHECK(dilemma::listed_difficulty(3, no_fourth) == 2);
    CHECK(dilemma::listed_difficulty(0, only_third) == 2);
    constexpr std::array only_fifth{false, false, false, false, true};
    CHECK(dilemma::listed_difficulty(1, only_fifth) == 4);
    CHECK(dilemma::listed_difficulty(2, {}) == std::nullopt);
}
