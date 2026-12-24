#pragma once

#include "sub_screen/movie.h"

#include <cstdint>
#include <vector>

namespace dilemma::sub_screen {

enum class TouchStep {
    down,
    move,
    up
};

struct TouchEvent {
    std::uint32_t pointer = 0;
    TouchStep step = TouchStep::down;
    Point at;
};

using TouchEvents = std::vector<TouchEvent>;

}
