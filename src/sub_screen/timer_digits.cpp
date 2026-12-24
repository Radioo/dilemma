#include "sub_screen/timer_digits.h"

#include "core/units.h"

#include <format>
#include <utility>

namespace dilemma::sub_screen::timer_digits {

void compose(AssetLibrary& assets, const Design& design, std::string (*digit_image)(int digit))
{
    for (int digit = 0; digit < units::decimal_base; ++digit) {
        const std::string image = digit_image(digit);
        assets.compose_image(tens_image(digit), {{.image = image, .place = design.tens}});
        ImageParts ones = design.plate;
        ones.push_back({.image = image, .place = design.ones});
        assets.compose_image(ones_image(digit), std::move(ones));
    }
}

std::string tens_image(int digit)
{
    return std::format("num_time_tens_{}", digit);
}

std::string ones_image(int digit)
{
    return std::format("num_time_ones_{}", digit);
}

}
