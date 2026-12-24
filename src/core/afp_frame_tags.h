#pragma once

#include "core/afp_pose.h"

#include <cstdint>
#include <optional>

namespace dilemma::afp_frame_tags {

inline constexpr std::uint32_t sprite_tag = 121;

struct Step {
    std::uintptr_t tags = 0;
    int frame = 0;
    int frames = 0;
};

struct PlacedObject {
    std::uint32_t character = 0;
    bool sprite = false;
    bool script_created = false;
    bool direct_image = false;
    bool position_locked = false;
};

struct NextPose {
    afp_pose::Pose pose;
    bool placed = false;
};

[[nodiscard]] std::uint32_t tag_type(std::uintptr_t tag);
[[nodiscard]] int frame_count(std::uintptr_t tags);
[[nodiscard]] bool runs_script(const Step& step);
[[nodiscard]] std::optional<NextPose> pose_after(
    const Step& step, const PlacedObject& object, const afp_pose::Pose& now);
[[nodiscard]] afp_pose::Camera camera_after(const Step& step, std::uint16_t camera_id, const afp_pose::Camera& now);

}
