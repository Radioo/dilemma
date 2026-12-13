#pragma once

#include "core/memory.h"

namespace dilemma::knob_input {

enum class TickSize {
    degrees30,
    degrees45
};

struct Sites {
    PointerSite kfca_poll_slot;
    CodeSite knob_delta;
    CodeSite knob_delta_quarter;
    PointerSite tick_vol_update_slot;
};

using FramesPerUpdate = int (*)();

bool install(const Sites& sites, FramesPerUpdate frames_per_update);
[[nodiscard]] int menu_ticks(int knob, TickSize size);

}
