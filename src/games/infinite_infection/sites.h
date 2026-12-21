#pragma once

#include "features/knob_input.h"

namespace dilemma::infinite_infection::sites {

inline constexpr knob_input::Sites knob_input{
    .kfca_poll_slot{0x155BE8, 0xDE820},
    .knob_delta{0xDEAC0, {0x83, 0xF8, 0x04, 0x7C, 0x05}},
    .knob_delta_quarter{0xDEA90, {0xE8, 0x2B, 0x00, 0x00, 0x00}},
    .tick_vol_update_slot{0x14A494, 0x94CE0},
    .knobs_now{0x0A},
    .knobs_before{0x12},
};

}
