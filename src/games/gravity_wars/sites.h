#pragma once

#include "features/knob_input.h"

namespace dilemma::gravity_wars::sites {

inline constexpr knob_input::Sites knob_input{
    .kfca_poll_slot{0x2C0C48, 0x1C63C0},
    .knob_delta{0x1C6750, {0x83, 0xF8, 0x04, 0x7C, 0x05}},
    .knob_delta_quarter{0x1C6720, {0xE8, 0x2B, 0x00, 0x00, 0x00}},
    .tick_vol_update_slot{0x29BC8C, 0x124290},
    .knobs_now{0x10},
    .knobs_before{0x18},
};

}
