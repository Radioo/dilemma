#pragma once

#include "features/system_sound.h"

namespace dilemma::infinite_infection {

inline constexpr system_sound::Layout system_sounds{.default_settings = 0x25B0,
    .snd_play = 0xD4050,
    .pin_digit = 12,
    .wrong_pin = 14,
    .move = 33,
    .window_opens = 103,
    .window_closes = 107};

}
