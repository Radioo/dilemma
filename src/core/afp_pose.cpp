#include "core/afp_pose.h"
#include "core/units.h"

#include <cmath>
#include <cstddef>

namespace dilemma::afp_pose {

namespace {

constexpr ColorTransform identity_color{1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f};
constexpr std::size_t camera_focal = 0;
constexpr std::size_t camera_height = 4;

float mix(float from, float to, float t)
{
    return from + ((to - from) * t);
}

template <std::size_t N>
std::array<float, N> linear_lerp(const std::array<float, N>& from, const std::array<float, N>& to, float t)
{
    std::array<float, N> out{};
    for (std::size_t i = 0; i < N; ++i) {
        out[i] = mix(from[i], to[i], t);
    }
    return out;
}

}

bool interpolable(const Pose& from, const Pose& to)
{
    return from.character == to.character && from.depth == to.depth && from.has_matrix3d == to.has_matrix3d
        && from.has_camera == to.has_camera;
}

Pose lerp(const Pose& from, const Pose& to, float t)
{
    Pose out = to;
    out.matrix = linear_lerp(from.matrix, to.matrix, t);
    out.anchor = linear_lerp(from.anchor, to.anchor, t);
    out.anchor_z = mix(from.anchor_z, to.anchor_z, t);
    if (to.has_matrix3d) {
        out.matrix3d = linear_lerp(from.matrix3d, to.matrix3d, t);
    }
    out.has_color = from.has_color || to.has_color;
    if (out.has_color) {
        out.color
            = linear_lerp(from.has_color ? from.color : identity_color, to.has_color ? to.color : identity_color, t);
    }
    if (to.has_camera) {
        out.camera = linear_lerp(from.camera, to.camera, t);
    }
    return out;
}

float camera_fov(const Camera& camera)
{
    return std::atan2(camera[camera_height] * units::half, camera[camera_focal]) / units::half;
}

}
