#pragma once

#include "core/lobby_songs.h"
#include "sub_screen/search_page.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace dilemma::infinite_infection::song_wheel {

using Chooser = std::optional<std::uint32_t> (*)(std::uintptr_t music_select);

bool install();
void jump_when_asked_by(Chooser chooser);
void jump_to_song(std::size_t song);
[[nodiscard]] const dilemma::sub_screen::SongChoice& song_choice();

[[nodiscard]] PlayableDifficulties playable_difficulties(std::uint32_t song);
[[nodiscard]] std::vector<std::uint32_t> shown_songs(std::uintptr_t music_select);

}
