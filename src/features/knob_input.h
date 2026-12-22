#pragma once

#include "core/memory.h"
#include "core/menu_ticks.h"

#include <cstdint>

namespace dilemma::knob_input {

struct Sites {
    PointerSite poll_slot;
    CodeSite knob_delta;
    CodeSite knob_delta_quarter;
    PointerSite tick_vol_update_slot;
    Field<std::uint16_t> knobs_now;
    Field<std::uint16_t> knobs_before;
};

using FramesPerUpdate = int (*)();
using ReadingsHeld = bool (*)();

[[nodiscard]] bool never_held();
bool install(const Sites& sites, FramesPerUpdate frames_per_update, ReadingsHeld readings_held);
[[nodiscard]] int delta(int knob);
[[nodiscard]] int delta_quarter(int knob);
[[nodiscard]] int menu_ticks(int knob, TickSize size);
void begin_poll_ahead();
void undo_poll_ahead();

}
