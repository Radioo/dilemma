#pragma once

#include "sub_screen/search_page.h"

#include <cstddef>
#include <cstdint>
#include <optional>

namespace dilemma::booth::song_wheel {

using Chooser = std::optional<std::int32_t> (*)(std::uintptr_t music_select);

bool install();
void jump_when_asked_by(Chooser chooser);
void jump_to_song(std::size_t song);
[[nodiscard]] const dilemma::sub_screen::SongChoice& song_choice();

}
