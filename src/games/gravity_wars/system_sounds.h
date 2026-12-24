#pragma once

#include "features/system_sound.h"
#include "games/gravity_wars/edition.h"

namespace dilemma::gravity_wars {

inline constexpr PerEdition<system_sound::Layout> system_sounds{
    .gravity_wars{.call = system_sound::Call::sound_on_stack,
        .default_settings = 0x2B00,
        .snd_play = 0x1B0AC0,
        .pin_digit = 13,
        .refused = 90,
        .move = 39,
        .window_opens = 109,
        .window_closes = 114},
    .heavenly_haven{.call = system_sound::Call::sound_on_stack,
        .default_settings = 0x32D0,
        .snd_play = 0x1F3E60,
        .pin_digit = 14,
        .refused = 80,
        .move = 37,
        .window_opens = 99,
        .window_closes = 103},
};

}
