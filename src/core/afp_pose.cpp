#include "core/afp_pose.h"
#include "core/units.h"

#include <cmath>
#include <cstddef>

namespace dilemma::afp_pose {

namespace {

constexpr std::size_t camera_focal = 0;
constexpr std::size_t camera_height = 4;
constexpr std::size_t x_axis = 0;
constexpr std::size_t y_axis = 4;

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

using Axis = std::array<float, 2>;

struct Axes {
    Axis x;
    Axis y;
};

float dot(const Axis& left, const Axis& right)
{
    return (left[0] * right[0]) + (left[1] * right[1]);
}

float cross(const Axis& left, const Axis& right)
{
    return (left[0] * right[1]) - (left[1] * right[0]);
}

bool mirrored(const Axes& from, const Axes& to)
{
    return cross(from.x, from.y) * cross(to.x, to.y) <= 0.0F;
}

float turn_between(const Axes& from, const Axes& to)
{
    if (mirrored(from, to)) {
        return 0.0F;
    }
    return std::atan2(cross(from.x, to.x) + cross(from.y, to.y), dot(from.x, to.x) + dot(from.y, to.y));
}

Axis turned(const Axis& axis, float angle)
{
    const float cosine = std::cos(angle);
    const float sine = std::sin(angle);
    return {(axis[0] * cosine) - (axis[1] * sine), (axis[0] * sine) + (axis[1] * cosine)};
}

Axes turning_lerp(const Axes& from, const Axes& to, float t)
{
    const float turn = turn_between(from, to);
    const float from_turn = turn * t;
    const float to_turn = from_turn - turn;
    return {.x = linear_lerp(turned(from.x, from_turn), turned(to.x, to_turn), t),
        .y = linear_lerp(turned(from.y, from_turn), turned(to.y, to_turn), t)};
}

afp_math::Matrix turning_lerp(const afp_math::Matrix& from, const afp_math::Matrix& to, float t)
{
    using namespace afp_math::matrix_index;
    const Axes axes = turning_lerp(Axes{{from[a], from[b]}, {from[c], from[d]}}, {{to[a], to[b]}, {to[c], to[d]}}, t);
    afp_math::Matrix out = linear_lerp(from, to, t);
    out[a] = axes.x[0];
    out[b] = axes.x[1];
    out[c] = axes.y[0];
    out[d] = axes.y[1];
    return out;
}

Matrix3d turning_lerp(const Matrix3d& from, const Matrix3d& to, float t)
{
    const Axes axes = turning_lerp(Axes{{from[x_axis], from[x_axis + 1]}, {from[y_axis], from[y_axis + 1]}},
        {{to[x_axis], to[x_axis + 1]}, {to[y_axis], to[y_axis + 1]}}, t);
    Matrix3d out = linear_lerp(from, to, t);
    out[x_axis] = axes.x[0];
    out[x_axis + 1] = axes.x[1];
    out[y_axis] = axes.y[0];
    out[y_axis + 1] = axes.y[1];
    return out;
}

}

Pose lerp(const Pose& from, const Pose& to, float t)
{
    Pose out = to;
    out.matrix = turning_lerp(from.matrix, to.matrix, t);
    out.anchor = linear_lerp(from.anchor, to.anchor, t);
    out.anchor_z = mix(from.anchor_z, to.anchor_z, t);
    if (to.has_matrix3d) {
        out.matrix3d = turning_lerp(from.matrix3d, to.matrix3d, t);
    }
    out.has_color = from.has_color || to.has_color;
    if (out.has_color) {
        out.color
            = linear_lerp(from.has_color ? from.color : identity_color, to.has_color ? to.color : identity_color, t);
    }
    return out;
}

Camera lerp(const Camera& from, const Camera& to, float t)
{
    return linear_lerp(from, to, t);
}

float camera_fov(const Camera& camera)
{
    return std::atan2(camera[camera_height] * units::half, camera[camera_focal]) / units::half;
}

}
