#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>

namespace dilemma {

[[nodiscard]] std::optional<std::size_t> next_lobby_position(
    std::span<const std::uint32_t> songs, std::span<const std::uint8_t> lobbies, std::size_t cursor);

}
