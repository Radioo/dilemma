#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/picture.h"

#include <string>

namespace dilemma::sub_screen::timer_digits {

struct Design {
    Box tens;
    Box ones;
    ImageParts plate;
};

void compose(AssetLibrary& assets, const Design& design, std::string (*digit_image)(int digit));
[[nodiscard]] std::string tens_image(int digit);
[[nodiscard]] std::string ones_image(int digit);

}
