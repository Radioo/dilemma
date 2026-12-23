#pragma once

#include "core/lane_place.h"
#include "core/memory.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::laser_places {

struct Sites {
    CodeSite draw_quad;
    std::uintptr_t safetyhook::Context::* section;
    Field<double> place;
    Field<double> length;
    LaneScroll (*scroll)(std::uintptr_t lasers);
};

[[nodiscard]] bool install(const Sites& sites);

}
