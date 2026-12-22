#pragma once

#include "features/knob_input.h"
#include "games/gravity_wars/edition.h"

namespace dilemma::gravity_wars::sites {

inline constexpr PerEdition<knob_input::Sites> knob_input{
    .gravity_wars{
        .poll_slot{0x2C0C48, 0x1C63C0},
        .knob_delta{0x1C6750, {0x83, 0xF8, 0x04, 0x7C, 0x05}},
        .knob_delta_quarter{0x1C6720, {0xE8, 0x2B, 0x00, 0x00, 0x00}},
        .tick_vol_update_slot{0x29BC8C, 0x124290},
        .knobs_now{0x10},
        .knobs_before{0x18},
    },
    .heavenly_haven{
        .poll_slot{0x338620, 0x20BF40},
        .knob_delta{0x20C2D0, {0x83, 0xF8, 0x04, 0x7C, 0x05}},
        .knob_delta_quarter{0x20C2A0, {0xE8, 0x2B, 0x00, 0x00, 0x00}},
        .tick_vol_update_slot{0x3081A0, 0x1374E0},
        .knobs_now{0x10},
        .knobs_before{0x18},
    },
};

}
