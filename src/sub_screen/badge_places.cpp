#include "sub_screen/badge_places.h"

#include "core/units.h"

namespace dilemma::sub_screen {

namespace {

float place_on_line(std::size_t position, std::size_t line_length, float step)
{
    return (static_cast<float>(position) - static_cast<float>(line_length - 1) * units::half) * step;
}

}

std::vector<Point> badge_places(std::size_t count, const BadgeSize& badge, const BadgeArea& area)
{
    const std::size_t lines = (count + area.columns - 1) / area.columns;
    std::vector<Point> places;
    for (std::size_t each = 0; each < count; ++each) {
        const float across = place_on_line(each % area.columns, area.columns, badge.width + area.gap);
        const float down = place_on_line(each / area.columns, lines, badge.height + area.gap);
        places.push_back({.x = area.middle.x + across, .y = area.middle.y + down});
    }
    return places;
}

}
