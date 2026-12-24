#include "games/gravity_wars/lobby_jump.h"

#include "core/lobby_songs.h"
#include "features/system_sound.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/music_select_layout.h"
#include "games/gravity_wars/song_wheel.h"
#include "games/gravity_wars/system_sounds.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>
#include <variant>
#include <vector>

namespace dilemma::gravity_wars::lobby_jump {

namespace {

namespace layout = music_select_layout;
namespace music_list = layout::music_list;

constexpr PerEdition<std::uintptr_t> button_pressed_rva{.gravity_wars = 0x41A20, .heavenly_haven = 0x469C0};
constexpr PerEdition<game::Global<std::uintptr_t>> matching_target_list{
    .gravity_wars{0x8143C2C}, .heavenly_haven{0x81CCD40}};

namespace CMusicMatchingTargetList {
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
    return function_at<ButtonPressedFn>(game::address(*button_pressed_rva))(bt_d) != 0;
}

std::vector<std::uint32_t> playable_lobby_songs(std::uint32_t wanted_difficulty)
{
    std::vector<std::uint32_t> songs;
    const std::uintptr_t targets = matching_target_list->get();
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

std::optional<std::uint32_t> next_lobby_song(std::uintptr_t scene)
{
    const std::uintptr_t list = layout::list_of(scene);
    const std::vector<std::uint32_t> lobbies = playable_lobby_songs(music_list::player_difficulty.get(list));
    const std::vector<std::uint32_t> songs = song_wheel::shown_songs(scene);
    const std::int32_t cursor = music_list::cursor->get(list);
    const bool on_song = cursor >= 0 && std::cmp_less(cursor, songs.size());
    const LobbyTarget target
        = next_lobby(songs, on_song ? std::optional{static_cast<std::size_t>(cursor)} : std::nullopt, lobbies);
    if (const auto* in_list = std::get_if<LobbyInList>(&target)) {
        return songs.at(in_list->position);
    }
    const auto* elsewhere = std::get_if<LobbyElsewhere>(&target);
    return elsewhere == nullptr ? std::nullopt : std::optional{elsewhere->song};
}

std::optional<std::uint32_t> chosen_lobby(std::uintptr_t scene)
{
    if (!lobby_button_pressed()) {
        return std::nullopt;
    }
    const std::optional<std::uint32_t> song = next_lobby_song(scene);
    if (!song) {
        game_log::write("lobbies: no song has a lobby");
        system_sound::play(*system_sounds, &system_sound::Layout::refused);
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
