#include "games/booth/lobby_jump.h"

#include "core/lobby_songs.h"
#include "games/booth/music_select.h"
#include "games/booth/song_wheel.h"
#include "games/booth/system_sounds.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <cstddef>
#include <cstdint>
#include <format>
#include <optional>
#include <span>
#include <utility>

namespace dilemma::booth::lobby_jump {

namespace {

constexpr std::uintptr_t button_pressed_rva = 0x154A0;
constexpr int bt_d = 7;

using ButtonPressedFn = std::uint8_t(__cdecl*)(int button);

bool lobby_button_pressed()
{
    return function_at<ButtonPressedFn>(game::address(button_pressed_rva))(bt_d) != 0;
}

std::optional<std::size_t> next_lobby(std::uintptr_t music_select)
{
    const std::int32_t count = music_select::shown_count.get(music_select);
    const std::int32_t cursor = music_select::cursor.get(music_select);
    if (count <= 0 || std::cmp_greater(count, music_select::list_capacity) || cursor < 0 || cursor >= count) {
        return std::nullopt;
    }
    const auto songs = music_select::song_rows.get(music_select);
    const auto lobbies = music_select::lobby_songs.get(music_select);
    return next_lobby_position(
        std::span{songs}.first(static_cast<std::size_t>(count)), lobbies, static_cast<std::size_t>(cursor));
}

std::optional<std::int32_t> chosen_lobby(std::uintptr_t music_select)
{
    if (!lobby_button_pressed()) {
        return std::nullopt;
    }
    const std::optional<std::size_t> target = next_lobby(music_select);
    if (!target) {
        game_log::write("lobbies: no song has a lobby");
        system_sound::play(system_sounds, &system_sound::Layout::wrong_pin);
        return std::nullopt;
    }
    game_log::write(std::format("lobbies: jump to position {}", *target));
    return static_cast<std::int32_t>(*target);
}

}

bool install()
{
    song_wheel::jump_when_asked_by(chosen_lobby);
    return song_wheel::install();
}

}
