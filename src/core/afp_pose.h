#pragma once

#include "core/afp_math.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::afp_pose {

inline constexpr std::size_t matrix3d_size = 16;
inline constexpr std::size_t color_size = 2 * afp_math::color_channels;
inline constexpr std::size_t camera_size = 6;

using Matrix3d = std::array<float, matrix3d_size>;
using ColorTransform = std::array<float, color_size>;
using Camera = std::array<float, camera_size>;

inline constexpr Matrix3d identity_matrix{
    1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
inline constexpr ColorTransform identity_color{1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f};

struct Pose {
    std::uint32_t character = 0;
    std::int32_t depth = 0;
    afp_math::Matrix matrix{};
    std::array<float, 2> anchor{};
    float anchor_z = 0.0f;
    bool has_matrix3d = false;
    bool only_matrix3d = false;
    Matrix3d matrix3d{};
    bool has_color = false;
    ColorTransform color{};

    bool operator==(const Pose&) const = default;
};

[[nodiscard]] Pose lerp(const Pose& from, const Pose& to, float t);
[[nodiscard]] Camera lerp(const Camera& from, const Camera& to, float t);
[[nodiscard]] float camera_fov(const Camera& camera);

}
