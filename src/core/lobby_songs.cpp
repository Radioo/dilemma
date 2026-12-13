#include "core/lobby_songs.h"

namespace dilemma {

namespace {

bool has_lobby(std::uint32_t song, std::span<const std::uint8_t> lobbies)
{
    return song < lobbies.size() && lobbies[song] != 0;
}

}

std::optional<std::size_t> next_lobby_position(
    std::span<const std::uint32_t> songs, std::span<const std::uint8_t> lobbies, std::size_t cursor)
{
    for (std::size_t step = 1; step <= songs.size(); ++step) {
        const std::size_t position = (cursor + step) % songs.size();
        if (has_lobby(songs[position], lobbies)) {
            return position;
        }
    }
    return std::nullopt;
}

}
