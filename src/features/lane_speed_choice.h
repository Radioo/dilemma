#pragma once

#include "core/memory.h"
#include "hook/game_module.h"

#include <array>
#include <cstdint>

namespace dilemma::lane_speed_choice {

struct Layout {
    CodeSite pad_read{};
    Field<std::uintptr_t> speed_pad{};
    game::Global<std::int32_t> scene{};
    std::int32_t song_scene = 0;
    game::Global<std::int32_t> song_speed{};
    std::array<game::Global<std::uint8_t>, 2> profile_speeds{};
};

bool install(const Layout& layout);
[[nodiscard]] int tenths();
void set_tenths(int tenths);

}
