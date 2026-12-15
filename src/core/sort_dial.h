#pragma once

#include <cstdint>

namespace dilemma::sort_dial {

struct Turn {
    std::int32_t position;
    std::int32_t remainder;
    std::int32_t last_step;
};

std::int32_t half_way_position(const Turn& turn);

}
