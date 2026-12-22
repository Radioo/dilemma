#pragma once

#include <cstdint>
#include <optional>

namespace dilemma::menu_poses {

struct WheelPose {
    int x;
    int y;
    float opacity;
};

struct RowPose {
    int distance;
    int opacity_percent;

    bool operator==(const RowPose&) const = default;
};

enum class MarkerUse : std::uint8_t {
    entering,
    selected,
    resting,
};

struct RisingPanel {
    int rest_y;
    double per_frame;
};

struct Point {
    int x;
    int y;

    bool operator==(const Point&) const = default;
};

struct CursorWalk {
    Point shown;
    Point target;
    Point target_halfway;
    double pixels_per_frame;
};

struct BrakingPanel {
    Point shown;
    Point target;
    double speed;
};

struct SlidingPanel {
    int y;
    int target;
    int per_frame;
    int lowest;
    int highest;
};

struct StripOffsets {
    float entering;
    float leaving;
};

[[nodiscard]] std::optional<int> halfway_through_next_halving(int target, int current);
[[nodiscard]] double wheel_place_halfway(double place, double past_target);
[[nodiscard]] WheelPose wheel_pose(double place);
[[nodiscard]] double eased_share(double frames, double length);
[[nodiscard]] std::optional<StripOffsets> strip_halfway(int frame);
[[nodiscard]] RowPose entering_row(double frames_left, double farthest);
[[nodiscard]] std::optional<int> rising_panel_halfway(int y, const RisingPanel& panel);
[[nodiscard]] std::optional<int> sliding_panel_halfway(const SlidingPanel& panel);
[[nodiscard]] Point walking_cursor_halfway(const CursorWalk& walk);
[[nodiscard]] Point braking_panel_halfway(const BrakingPanel& panel);
[[nodiscard]] int turned_page_percent(double frames);
[[nodiscard]] int marker_offset(int frames, int distance);
[[nodiscard]] int marker_size_step(int percent, MarkerUse use);
[[nodiscard]] bool page_scrolls(int before, int after);

}
