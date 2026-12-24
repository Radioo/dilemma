#pragma once

#include <cstdint>

namespace dilemma::system_sound {

struct Layout {
    std::uintptr_t default_settings = 0;
    std::uintptr_t snd_play = 0;
    int pin_digit = 0;
    int wrong_pin = 0;
    int move = 0;
    int window_opens = 0;
    int window_closes = 0;
};

void play(const Layout& layout, int Layout::* sound);

}
