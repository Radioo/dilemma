#pragma once

#include <optional>

namespace dilemma::menu_poses {

struct WheelPose {
    int x;
    int y;
    float opacity;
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
[[nodiscard]] int marker_offset(int frames, int distance);
[[nodiscard]] bool page_scrolls(int before, int after);

}
