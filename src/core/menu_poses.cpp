#include "core/menu_poses.h"

#include <cmath>
#include <cstdlib>
#include <numbers>

namespace dilemma::menu_poses {

namespace {

constexpr double half = 0.5;
constexpr double kept_after_half_a_halving = half * std::numbers::sqrt2;

constexpr int wheel_x = 300;
constexpr int wheel_y = 220;
constexpr double wheel_x_step = -30.0;
constexpr double wheel_y_step = -54.0;
constexpr double wheel_opacity = 0.800000011920929;
constexpr double wheel_fade = 3.0;

constexpr double slide_steepness = 3.0;
constexpr double slide_reach = 2.0;

constexpr int strip_period = 300;
constexpr int strip_still_frames = 240;
constexpr int strip_slide_frames = strip_period - strip_still_frames;
constexpr double strip_width = 800.0;
constexpr double strip_kept_after_slide = 0.001;

constexpr int marker_spread_frames = 10;
constexpr int page_step_limit = 49;

}

std::optional<int> halfway_through_next_halving(int target, int current)
{
    const int gap = target - current;
    if (gap / 2 == 0) {
        return std::nullopt;
    }
    return target - static_cast<int>(gap * kept_after_half_a_halving);
}

double wheel_place_halfway(double place, double past_target)
{
    return place + past_target * (1.0 - kept_after_half_a_halving);
}

WheelPose wheel_pose(double place)
{
    return {.x = wheel_x - static_cast<int>(place * wheel_x_step),
        .y = wheel_y - static_cast<int>(place * wheel_y_step),
        .opacity = static_cast<float>(wheel_opacity - std::abs(place) / wheel_fade)};
}

double eased_share(double frames, double length)
{
    return 1.0 / (1.0 + std::exp(-slide_steepness * (slide_reach * frames / length - 1.0)));
}

std::optional<StripOffsets> strip_halfway(int frame)
{
    const int slid = frame % strip_period - strip_still_frames;
    if (slid < 0 || slid >= strip_slide_frames - 1) {
        return std::nullopt;
    }
    const double kept = std::pow(strip_kept_after_slide, (slid + half) / strip_slide_frames);
    const double moved = (1.0 - kept) * strip_width;
    return StripOffsets{.entering = static_cast<float>(std::floor(strip_width - moved)),
        .leaving = static_cast<float>(std::floor(-moved))};
}

int marker_offset(int frames, int distance)
{
    return frames * distance / marker_spread_frames;
}

bool page_scrolls(int before, int after)
{
    return std::abs(after - before) <= page_step_limit;
}

}
