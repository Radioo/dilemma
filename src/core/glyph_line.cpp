#include "core/glyph_line.h"

namespace dilemma::glyph_line {

namespace {

struct Scale {
    float x;
    float y;
};

Scale scale_of(const CutRect& ink, const Cell& cell)
{
    return {cell.width / static_cast<float>(ink.width), cell.height / static_cast<float>(ink.height)};
}

}

afp_math::Matrix upright(const CutRect& ink, const Cell& cell, float x)
{
    const Scale scale = scale_of(ink, cell);
    return {
        scale.x, 0.0F, 0.0F, scale.y, x - static_cast<float>(ink.x) * scale.x, -static_cast<float>(ink.y) * scale.y};
}

afp_math::Matrix upside_down(const CutRect& ink, const Cell& cell, float x)
{
    const Scale scale = scale_of(ink, cell);
    return {-scale.x, 0.0F, 0.0F, -scale.y, x + static_cast<float>(ink.x + ink.width) * scale.x,
        static_cast<float>(ink.y + ink.height) * scale.y};
}

}
