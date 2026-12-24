#include "games/vivid_wave/lobby_jump.h"

#include "core/lobby_songs.h"
#include "core/memory.h"
#include "features/system_sound.h"
#include "games/vivid_wave/song_wheel.h"
#include "games/vivid_wave/system_sounds.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <cstdint>
#include <optional>
#include <variant>
#include <vector>

namespace dilemma::vivid_wave::lobby_jump {

namespace {

constexpr game::Global<std::uintptr_t> matching_target_list{0x886210};
constexpr game::Function<bool (*)(int)> button_pressed{0x40DA80};
constexpr int bt_d = 7;

namespace CMusicMatchingTargetList {
constexpr Field<std::uintptr_t> head{0x58};
}

namespace list_node {
constexpr Field<std::uintptr_t> next{0x00};
constexpr Field<std::uint32_t> music_id{0x10};
}

std::vector<std::uint32_t> playable_lobby_songs(std::uint32_t wanted_difficulty)
{
    std::vector<std::uint32_t> songs;
    const std::uintptr_t targets = matching_target_list.get();
    if (targets == 0) {
        return songs;
    }
    const std::uintptr_t head = CMusicMatchingTargetList::head.get(targets);
    for (std::uintptr_t node = list_node::next.get(head); node != head; node = list_node::next.get(node)) {
        const std::uint32_t song = list_node::music_id.get(node);
        if (song_wheel::difficulty_in_list(song, wanted_difficulty)) {
            songs.push_back(song);
        }
    }
    return songs;
}

std::optional<std::uint32_t> next_lobby_song(std::uintptr_t list)
{
    const std::vector<std::uint32_t> songs = song_wheel::shown_songs(list);
    const LobbyTarget target
        = next_lobby(songs, song_wheel::cursor(list), playable_lobby_songs(song_wheel::player_difficulty(list)));
    if (const auto* in_list = std::get_if<LobbyInList>(&target)) {
        return songs.at(in_list->position);
    }
    const auto* elsewhere = std::get_if<LobbyElsewhere>(&target);
    return elsewhere == nullptr ? std::nullopt : std::optional{elsewhere->song};
}

std::optional<std::uint32_t> chosen_lobby(std::uintptr_t list)
{
    if (!button_pressed.get()(bt_d) || !song_wheel::lists_songs(list)) {
        return std::nullopt;
    }
    const std::optional<std::uint32_t> song = next_lobby_song(list);
    if (!song) {
        game_log::write("lobbies: no song has a lobby");
        system_sound::play(system_sounds, &system_sound::Layout::refused);
    }
    return song;
}

}

bool install()
{
    song_wheel::jump_when_asked_by(chosen_lobby);
    return song_wheel::install();
}

}
