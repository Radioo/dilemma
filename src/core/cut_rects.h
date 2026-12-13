#pragma once

#include <span>
#include <vector>

namespace dilemma {

struct CutRect {
    int x;
    int y;
    int width;
    int height;

    friend bool operator==(const CutRect&, const CutRect&) = default;
};

[[nodiscard]] std::vector<CutRect> rects_around(int width, int height, std::span<const CutRect> holes);

}
