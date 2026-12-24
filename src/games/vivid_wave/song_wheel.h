#pragma once

#include "sub_screen/search_page.h"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <vector>

namespace dilemma::vivid_wave::song_wheel {

using Chooser = std::optional<std::uint32_t> (*)(std::uintptr_t list);

bool install();
void jump_when_asked_by(Chooser chooser);
void jump_to_song(std::size_t song);
[[nodiscard]] const dilemma::sub_screen::SongChoice& song_choice();

[[nodiscard]] std::optional<std::size_t> difficulty_in_list(std::uint32_t song, std::uint32_t wanted);
[[nodiscard]] std::uint32_t player_difficulty(std::uintptr_t list);
[[nodiscard]] std::optional<std::size_t> cursor(std::uintptr_t list);
[[nodiscard]] bool lists_songs(std::uintptr_t list);
[[nodiscard]] std::vector<std::uint32_t> shown_songs(std::uintptr_t list);

}
