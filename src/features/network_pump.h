#pragma once

#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::network_pump {

struct Layout {
    CodeSite pump_call;
    game::Function<void(__cdecl*)()> pump;
};

using UpdateCount = std::uint64_t (*)();

bool install(const Layout& layout, UpdateCount updates);

}
