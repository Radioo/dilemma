#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <variant>

namespace dilemma {

struct LobbyInList {
    std::size_t position = 0;
};

struct LobbyElsewhere {
    std::uint32_t song = 0;
};

using LobbyTarget = std::variant<std::monostate, LobbyInList, LobbyElsewhere>;

constexpr std::size_t difficulty_count = 4;
using PlayableDifficulties = std::array<bool, difficulty_count>;

[[nodiscard]] std::optional<std::size_t> next_lobby_position(
    std::span<const std::uint32_t> songs, std::span<const std::uint8_t> lobbies, std::size_t cursor);

[[nodiscard]] LobbyTarget next_lobby(
    std::span<const std::uint32_t> list, std::optional<std::size_t> cursor, std::span<const std::uint32_t> lobby_songs);

[[nodiscard]] std::optional<std::size_t> listed_difficulty(std::size_t wanted, const PlayableDifficulties& playable);

}
