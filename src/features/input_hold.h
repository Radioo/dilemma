#pragma once

#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::input_hold {

struct Layout {
    CodeSite status_read;
    game::Global<std::uint8_t> song_playing;
    game::Global<std::int32_t> scene;
};

using UpdateCount = std::uint64_t (*)();

bool install(const Layout& layout, UpdateCount updates);
[[nodiscard]] bool held();

}
