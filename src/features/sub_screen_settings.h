#pragma once

#include "sub_screen/request.h"
#include "sub_screen/settings.h"

namespace dilemma::sub_screen_settings {

inline constexpr int loudest_headphones = 7;

struct GameSettings {
    bool (*headphones_plugged_in)();
    int (*headphone_level)();
    void (*set_headphone_level)(int level);
    bool (*sound_offset_works)();
};

[[nodiscard]] sub_screen::Settings current(const GameSettings& game);
void apply(const GameSettings& game, const sub_screen::Change& change);

}
