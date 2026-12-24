#pragma once

#include "hook/game_module.h"

#include <array>
#include <cstdint>

namespace dilemma::vivid_wave::scene_id {

inline constexpr game::Global<std::int32_t> current{0x850268};

inline constexpr std::array title_scenes{4, 12, 13, 14, 19, 20};
inline constexpr std::array credit_over_scenes{9, 33};
inline constexpr std::array song_scenes{15, 16, 18};
inline constexpr std::int32_t music_select = 17;

}
