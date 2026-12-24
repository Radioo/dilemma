#include "games/infinite_infection/lobby_jump.h"

#include "core/lobby_songs.h"
#include "features/system_sound.h"
#include "games/infinite_infection/music_select.h"
#include "games/infinite_infection/song_wheel.h"
#include "games/infinite_infection/system_sounds.h"
#include "hook/game_log.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace dilemma::infinite_infection::lobby_jump {

namespace {

constexpr std::uintptr_t button_pressed_rva = 0x1FF40;
constexpr game::Global<std::uintptr_t> matching_target_list{0x51B2E74};

namespace cMusicMatchingTargetList {
constexpr Field<std::uintptr_t> head{0x50};
}

namespace list_node {
constexpr Field<std::uintptr_t> next{0x00};
constexpr Field<std::uint32_t> music_id{0x08};
}

constexpr int bt_d = 7;

using ButtonPressedFn = std::uint8_t(__cdecl*)(int button);

bool lobby_button_pressed()
{
    return function_at<ButtonPressedFn>(game::address(button_pressed_rva))(bt_d) != 0;
}

bool playable_near(std::uint32_t song, std::uint32_t wanted_difficulty)
{
    return listed_difficulty(wanted_difficulty, song_wheel::playable_difficulties(song)).has_value();
}

std::vector<std::uint32_t> playable_lobby_songs(std::uint32_t wanted_difficulty)
{
    std::vector<std::uint32_t> songs;
    const std::uintptr_t targets = matching_target_list.get();
    if (targets == 0) {
        return songs;
    }
    const std::uintptr_t head = cMusicMatchingTargetList::head.get(targets);
    for (std::uintptr_t node = list_node::next.get(head); node != head; node = list_node::next.get(node)) {
        const std::uint32_t song = list_node::music_id.get(node);
        if (playable_near(song, wanted_difficulty)) {
            songs.push_back(song);
        }
    }
    return songs;
}

std::optional<std::uint32_t> next_lobby_song(std::uintptr_t music_select)
{
    const std::uintptr_t music_list = cMusicSelectScene::music_list.get(music_select);
    const std::vector<std::uint32_t> lobbies = playable_lobby_songs(cMusicList::player_difficulty.get(music_list));
    const std::vector<std::uint32_t> songs = song_wheel::shown_songs(music_select);
    const std::int32_t cursor = cMusicList::cursor.get(music_list);
    const bool on_song = cursor >= 0 && std::cmp_less(cursor, songs.size());
    const LobbyTarget target
        = next_lobby(songs, on_song ? std::optional{static_cast<std::size_t>(cursor)} : std::nullopt, lobbies);
    if (const auto* in_list = std::get_if<LobbyInList>(&target)) {
        return songs.at(in_list->position);
    }
    const auto* elsewhere = std::get_if<LobbyElsewhere>(&target);
    return elsewhere == nullptr ? std::nullopt : std::optional{elsewhere->song};
}

std::optional<std::uint32_t> chosen_lobby(std::uintptr_t music_select)
{
    if (!lobby_button_pressed()) {
        return std::nullopt;
    }
    const std::optional<std::uint32_t> song = next_lobby_song(music_select);
    if (!song) {
        game_log::write("lobbies: no song has a lobby");
        system_sound::play(system_sounds, &system_sound::Layout::wrong_pin);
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
