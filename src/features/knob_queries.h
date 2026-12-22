#pragma once

#include "core/memory.h"

namespace dilemma::knob_queries {

struct Sites {
    CodeSite delta;
    CodeSite delta_quarter;
};

[[nodiscard]] bool matches(const Sites& sites);
[[nodiscard]] bool install(const Sites& sites);

}
