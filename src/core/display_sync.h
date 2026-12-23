#pragma once

#include <cstdint>

namespace dilemma::display_sync {

struct Refresh {
    std::int64_t period = 0;
    double position = 0.0;
};

[[nodiscard]] std::int64_t picture_shift(const Refresh& refresh, std::int64_t picture_period);
[[nodiscard]] bool shows_every_picture(double display_hz);

}
