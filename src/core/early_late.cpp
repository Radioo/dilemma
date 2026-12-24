#include "core/early_late.h"

#include "core/units.h"

#include <array>
#include <cmath>
#include <cstddef>
#include <cstdlib>

namespace dilemma::early_late {

namespace {

constexpr double ticks_per_second = 60.0;
constexpr std::int32_t narrowest_near = widest_critical + 1;
constexpr std::array places_in_other_order{0, 2, 1, 4, 3};

}

std::int32_t offset_with_word(std::int32_t offset, WantedWords wanted)
{
    if (std::abs(offset) > widest_critical) {
        return wanted.nears ? offset : 0;
    }
    if (offset == 0 || !wanted.criticals) {
        return 0;
    }
    return offset < 0 ? -narrowest_near : narrowest_near;
}

int early_milliseconds(std::int32_t offset)
{
    return static_cast<int>(std::lround(-offset * units::milliseconds_per_second / ticks_per_second));
}

int other_order_of_places(int place)
{
    return places_in_other_order.at(static_cast<std::size_t>(place));
}

}
