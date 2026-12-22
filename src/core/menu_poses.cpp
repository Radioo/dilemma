#include "core/menu_poses.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <numeric>

namespace dilemma::menu_poses {

namespace {

constexpr double half = 0.5;
constexpr double panel_brakes_by = 0.5;
constexpr double slowest_panel = 1.0;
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
constexpr int marker_small_percent = 75;
constexpr int marker_large_percent = 100;
constexpr int marker_percent_per_frame = 5;
constexpr int page_step_limit = 49;

constexpr double row_pixels_per_frame = 11.0;
constexpr double row_percent_per_frame = 4.0;
constexpr double row_fades_in_from = 25.0;
constexpr double row_opaque = 100.0;

constexpr double page_fades_out_for = 5.0;
constexpr double page_fades_in_for = 10.0;
constexpr double page_faint_percent = 30.0;
constexpr double page_fade_percent = 70.0;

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

RowPose entering_row(double frames_left, double farthest)
{
    const double distance = std::clamp(frames_left * row_pixels_per_frame, 0.0, farthest);
    const double percent = std::clamp((row_fades_in_from - frames_left) * row_percent_per_frame, 0.0, row_opaque);
    return {.distance = static_cast<int>(distance), .opacity_percent = static_cast<int>(percent)};
}

std::optional<int> rising_panel_halfway(int y, const RisingPanel& panel)
{
    if (y <= panel.rest_y) {
        return std::nullopt;
    }
    return std::max(panel.rest_y, static_cast<int>(y - panel.per_frame * half));
}

std::optional<int> sliding_panel_halfway(const SlidingPanel& panel)
{
    const int shown = std::clamp(panel.y, panel.lowest, panel.highest);
    const int step = panel.target > shown ? panel.per_frame : -panel.per_frame;
    const int next = std::clamp(shown + step, panel.lowest, panel.highest);
    if (panel.target == shown || next == shown) {
        return std::nullopt;
    }
    return std::midpoint(shown, next);
}

Point walking_cursor_halfway(const CursorWalk& walk)
{
    const int left_x = walk.target.x - walk.shown.x;
    const int left_y = walk.target.y - walk.shown.y;
    const double distance = std::hypot(left_x, left_y);
    if (distance > walk.pixels_per_frame) {
        const double share = walk.pixels_per_frame * half / distance;
        return {
            .x = walk.shown.x + static_cast<int>(left_x * share), .y = walk.shown.y + static_cast<int>(left_y * share)};
    }
    return {.x = walk.shown.x + left_x / 2 + walk.target_halfway.x - walk.target.x,
        .y = walk.shown.y + left_y / 2 + walk.target_halfway.y - walk.target.y};
}

Point braking_panel_halfway(const BrakingPanel& panel)
{
    const int left_x = panel.target.x - panel.shown.x;
    const int left_y = panel.target.y - panel.shown.y;
    const double distance = std::hypot(left_x, left_y);
    const double next_speed = panel.speed - panel_brakes_by;
    const bool arrives = next_speed > distance || next_speed < slowest_panel;
    const double share = arrives ? half : panel.speed * half / distance;
    return {
        .x = panel.shown.x + static_cast<int>(left_x * share), .y = panel.shown.y + static_cast<int>(left_y * share)};
}

int turned_page_percent(double frames)
{
    const double fade = frames < page_fades_out_for ? (page_fades_out_for - frames) / page_fades_out_for
                                                    : (frames - page_fades_out_for) / page_fades_in_for;
    return static_cast<int>(page_faint_percent + page_fade_percent * std::min(fade, 1.0));
}

int marker_offset(int frames, int distance)
{
    return frames * distance / marker_spread_frames;
}

int marker_size_step(int percent, MarkerUse use)
{
    switch (use) {
    case MarkerUse::entering:
        return percent < marker_small_percent ? marker_percent_per_frame : 0;
    case MarkerUse::selected:
        return percent < marker_large_percent ? marker_percent_per_frame : 0;
    case MarkerUse::resting:
        break;
    }
    return percent > marker_small_percent ? -marker_percent_per_frame : 0;
}

bool page_scrolls(int before, int after)
{
    return std::abs(after - before) <= page_step_limit;
}

}
