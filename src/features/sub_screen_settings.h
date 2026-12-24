#pragma once

#include "features/play_offsets.h"
#include "sub_screen/request.h"
#include "sub_screen/settings.h"

namespace dilemma::sub_screen_settings {

struct GameValue {
    int (*get)();
    void (*set)(int value);
};

struct GameOffsets {
    GameValue sound{};
    GameValue picture{};
    int limit = 0;
    sub_screen::OffsetUnit unit = sub_screen::OffsetUnit::millisecond;
    bool (*sound_works)() = nullptr;
};

[[nodiscard]] bool always();

[[nodiscard]] constexpr GameOffsets own_offsets(bool (*sound_works)())
{
    using namespace play_offsets;
    return {.sound{.get = value_of<audio>, .set = set_value<audio>},
        .picture{.get = value_of<video>, .set = set_value<video>},
        .limit = limit_ms,
        .sound_works = sound_works};
}

struct GameSettings {
    bool (*headphones_plugged_in)() = nullptr;
    int (*headphone_level)() = nullptr;
    int loudest_headphones = 0;
    void (*set_headphone_level)(int level) = nullptr;
    GameOffsets offsets = own_offsets(always);
    GameValue lane_speed_tenths{};
    GameValue judgement_place{};
};

[[nodiscard]] sub_screen::Settings current(const GameSettings& game);
void apply(const GameSettings& game, const sub_screen::Change& change);

}
