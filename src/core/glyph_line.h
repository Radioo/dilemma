#pragma once

#include "core/afp_math.h"
#include "core/cut_rects.h"

namespace dilemma::glyph_line {

struct Cell {
    float width;
    float height;
};

[[nodiscard]] afp_math::Matrix upright(const CutRect& ink, const Cell& cell, float x);
[[nodiscard]] afp_math::Matrix upside_down(const CutRect& ink, const Cell& cell, float x);

}
