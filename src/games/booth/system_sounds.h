#pragma once

#include "features/system_sound.h"

namespace dilemma::booth {

inline constexpr system_sound::Layout system_sounds{.default_settings = 0x2500,
    .snd_play = 0x78D20,
    .pin_digit = 11,
    .wrong_pin = 13,
    .move = 32,
    .window_opens = 102,
    .window_closes = 106};

}
