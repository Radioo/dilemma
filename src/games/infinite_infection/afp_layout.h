#pragma once

#include "core/afp_pose.h"
#include "core/memory.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::infinite_infection::afp_layout {

namespace code {
inline constexpr CodeSite clip_lookup{0xEC1B0, {0x8B, 0x54, 0x24, 0x04, 0x0F}};
inline constexpr CodeSite tag_character_id{0x40F00, {0x56, 0x8B, 0x74, 0x24, 0x08}};
inline constexpr CodeSite set_play_work_character{0xB4D00, {0x56, 0x57, 0x53, 0x55, 0x83}};
inline constexpr CodeSite update_draw_flags{0xB9A40, {0x56, 0x57, 0x56, 0x8B, 0x74}};
inline constexpr CodeSite enter_layer{0x5A30, {0x57, 0x8B, 0x54, 0x24, 0x08}};
inline constexpr CodeSite restore_layer{0x59B0, {0x8B, 0x44, 0x24, 0x04, 0x57}};
inline constexpr CodeSite layer_advance{0x15170, {0x56, 0x57, 0x53, 0x55, 0x83}};
inline constexpr CodeSite layer_draw{0x15CB0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}};
inline constexpr CodeSite object_create{0xEBF60, {0x56, 0x57, 0x53, 0x55, 0x83}};
}

namespace module {
inline constexpr Field<std::uint32_t> current_stream{0x1C534C};
inline constexpr Field<std::uint32_t> current_layer{0x1C5350};
inline constexpr Field<std::uint8_t> export_flag{0x1C535C};
}

namespace layer {
inline constexpr std::uint32_t frozen = 0x40;
inline constexpr Field<std::uint32_t> attributes{0x00};
inline constexpr Field<float> speed{0x2C};
inline constexpr Field<float> fps{0x30};
inline constexpr Field<float> accumulator{0x38};
inline constexpr Field<std::uintptr_t> root_clip{0x14C};
}

namespace object {
inline constexpr std::uint32_t script_created = 0x2;
inline constexpr std::uint32_t dead = 0x4;
inline constexpr std::uint32_t script_controlled = 0x40000;
inline constexpr std::uint32_t placed_color = 0x8000000;
inline constexpr std::size_t pose_block_size = 0x70;
using PoseBlock = std::array<std::uint8_t, pose_block_size>;
inline constexpr Field<std::uint32_t> layer_id{0x00};
inline constexpr Field<std::uint32_t> flags{0x20};
inline constexpr Field<std::uint32_t> placed_fields{0x24};
inline constexpr Field<std::int32_t> depth{0x28};
inline constexpr Field<std::uintptr_t> character{0x2C};
inline constexpr Field<std::uintptr_t> parent{0x34};
inline constexpr Field<std::uintptr_t> first_child{0x38};
inline constexpr Field<std::uintptr_t> next{0x40};
inline constexpr Field<std::uint16_t> frame{0x58};
inline constexpr Field<PoseBlock> pose_block{0x60};
inline constexpr Field<std::array<float, 3>> anchor{0x60};
inline constexpr Field<std::uint8_t> matrix_identity{0x6C};
inline constexpr Field<std::uint8_t> has_anchor{0x6D};
inline constexpr Field<afp_pose::Matrix3d> matrix{0x70};
inline constexpr Field<afp_pose::ColorTransform> color{0xB0};
inline constexpr Field<std::uint32_t> id{0x11C};
}

namespace image_info {
inline constexpr std::size_t size = 48;
inline constexpr Field<std::int32_t> width{0x14};
inline constexpr Field<std::int32_t> height{0x18};
}

}
