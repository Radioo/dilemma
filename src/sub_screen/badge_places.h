#pragma once

#include "sub_screen/movie.h"

#include <cstddef>
#include <vector>

namespace dilemma::sub_screen {

struct BadgeSize {
    float width = 0.0F;
    float height = 0.0F;
};

struct BadgeArea {
    Point middle;
    std::size_t columns = 1;
    float gap = 0.0F;
};

[[nodiscard]] std::vector<Point> badge_places(std::size_t count, const BadgeSize& badge, const BadgeArea& area);

}
