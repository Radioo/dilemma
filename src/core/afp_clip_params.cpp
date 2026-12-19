#include "core/afp_clip_params.h"

#include <algorithm>
#include <array>

namespace dilemma::afp_clip_params {

namespace {

constexpr std::uint32_t global_position = 0x1008;
constexpr std::uint32_t global_color_multiply = 0x100A;
constexpr std::uint32_t global_color_add = 0x100B;
constexpr std::uint32_t global_rotation = 0x100C;
constexpr std::uint32_t global_scale = 0x100D;
constexpr std::uint32_t global_matrix = 0x100F;
constexpr std::uint32_t anchor = 0x101B;
constexpr std::array pose_modes{
    global_position, global_color_multiply, global_color_add, global_rotation, global_scale, global_matrix, anchor};
constexpr std::uint32_t color_multiply = 0x1004;
constexpr std::uint32_t color_add = 0x1005;
constexpr std::array color_modes{color_multiply, color_add, global_color_multiply, global_color_add};
constexpr std::uint32_t width = 0x1015;
constexpr std::uint32_t height = 0x1016;
constexpr std::uint32_t bounds = 0x1017;

}

bool reads_global_pose(std::uint32_t mode)
{
    return std::ranges::contains(pose_modes, mode);
}

bool reads_bounds(std::uint32_t mode)
{
    return mode == width || mode == height || mode == bounds;
}

bool writes_color(std::uint32_t mode)
{
    return std::ranges::contains(color_modes, mode);
}

}
