#include "core/lobby_songs.h"

#include <algorithm>
#include <vector>

namespace dilemma {

namespace {

bool has_lobby(std::uint32_t song, std::span<const std::uint8_t> lobbies)
{
    return song < lobbies.size() && lobbies[song] != 0;
}

std::vector<std::uint8_t> flags_of(std::span<const std::uint32_t> lobby_songs)
{
    std::vector<std::uint8_t> flags;
    for (const std::uint32_t song : lobby_songs) {
        flags.resize(std::max(flags.size(), static_cast<std::size_t>(song) + 1));
        flags[song] = 1;
    }
    return flags;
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

LobbyTarget next_lobby(
    std::span<const std::uint32_t> list, std::optional<std::size_t> cursor, std::span<const std::uint32_t> lobby_songs)
{
    const std::vector<std::uint8_t> lobbies = flags_of(lobby_songs);
    const auto elsewhere = std::ranges::find_if(
        lobby_songs, [list](std::uint32_t song) { return std::ranges::find(list, song) == list.end(); });
    const std::size_t before_first = list.empty() ? 0 : list.size() - 1;
    const std::optional<std::size_t> position = next_lobby_position(list, lobbies, cursor.value_or(before_first));
    const bool list_visited = !position || (cursor && has_lobby(list[*cursor], lobbies) && *position <= *cursor);
    if (elsewhere != lobby_songs.end() && list_visited) {
        return LobbyElsewhere{*elsewhere};
    }
    if (position) {
        return LobbyInList{*position};
    }
    return {};
}

std::optional<std::size_t> listed_difficulty(std::size_t wanted, const PlayableDifficulties& playable)
{
    for (std::size_t step = 0; step < playable.size(); ++step) {
        const std::size_t difficulty = (wanted + playable.size() - step) % playable.size();
        if (playable[difficulty]) {
            return difficulty;
        }
    }
    return std::nullopt;
}

}
