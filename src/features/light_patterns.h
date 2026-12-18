#pragma once

#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::light_patterns {

struct Layout {
    CodeSite pattern_step;
    std::uintptr_t pattern_step_return;
};

using UpdateCount = std::uint64_t (*)();

bool install(const Layout& layout, UpdateCount updates);

}
