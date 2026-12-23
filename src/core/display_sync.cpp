#include "core/display_sync.h"

#include <cmath>

namespace dilemma::display_sync {

namespace {

constexpr double pace_tolerance = 0.002;
constexpr double middle_of_refresh = 0.5;
constexpr double slide_share = 1.0 / 16.0;
constexpr double slowest_even_display_hz = 119.0;

bool shown_evenly(std::int64_t refresh_period, std::int64_t picture_period)
{
    if (refresh_period <= 0) {
        return false;
    }
    const double refreshes = static_cast<double>(picture_period) / static_cast<double>(refresh_period);
    const double nearest = std::round(refreshes);
    return nearest >= 1.0 && std::abs(refreshes / nearest - 1.0) < pace_tolerance;
}

}

std::int64_t picture_shift(const Refresh& refresh, std::int64_t picture_period)
{
    if (!shown_evenly(refresh.period, picture_period)) {
        return 0;
    }
    const double early = middle_of_refresh - refresh.position;
    return static_cast<std::int64_t>(early * static_cast<double>(refresh.period) * slide_share);
}

bool shows_every_picture(double display_hz)
{
    const bool unknown = display_hz <= 0.0;
    return unknown || display_hz >= slowest_even_display_hz;
}

}
