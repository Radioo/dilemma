#pragma once

#include "core/afp_pose.h"
#include "core/memory.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::afp_layer_layout {

namespace code {
inline constexpr CodeSite clip_lookup{0xEC1B0, {0x8B, 0x54, 0x24, 0x04, 0x0F}};
inline constexpr CodeSite stream_data{0x5BA0, {0x8B, 0x44, 0x24, 0x04, 0x8B}};
inline constexpr CodeSite tag_character_id{0x40F00, {0x56, 0x8B, 0x74, 0x24, 0x08}};
inline constexpr CodeSite set_play_work_character{0xB4D00, {0x56, 0x57, 0x53, 0x55, 0x83}};
inline constexpr CodeSite update_draw_flags{0xB9A40, {0x56, 0x57, 0x56, 0x8B, 0x74}};
inline constexpr CodeSite enter_layer{0x5A30, {0x57, 0x8B, 0x54, 0x24, 0x08}};
inline constexpr CodeSite restore_layer{0x59B0, {0x8B, 0x44, 0x24, 0x04, 0x57}};
}

namespace module {
inline constexpr Field<std::uint32_t> current_stream{0x1C534C};
inline constexpr Field<std::uint32_t> current_layer{0x1C5350};
inline constexpr Field<std::uint8_t> export_flag{0x1C535C};
}

namespace layer {
inline constexpr std::uint32_t written_flag_bits = 0x6;
inline constexpr unsigned id_table_shift = 27;
inline constexpr std::uint32_t id_table_mask = 0xF;
inline constexpr std::uint32_t id_slot_mask = 0xFFFF;
inline constexpr Field<std::uint32_t> attributes{0x00};
inline constexpr Field<std::int32_t> users{0x04};
inline constexpr Field<std::uint32_t> flags{0x08};
inline constexpr Field<std::uint32_t> written_flags{0x14};
inline constexpr Field<std::uint32_t> id{0x1C};
inline constexpr Field<float> speed{0x2C};
inline constexpr Field<float> fps{0x30};
inline constexpr Field<float> accumulator{0x38};
inline constexpr Field<afp_pose::Matrix3d> matrix{0xD0};
inline constexpr Field<std::uintptr_t> color{0x120};
inline constexpr Field<std::uintptr_t> root_clip{0x14C};
}

namespace object {
inline constexpr std::uint32_t script_created = 0x2;
inline constexpr std::uint32_t dead = 0x4;
inline constexpr std::uint32_t placed_color = 0x8000000;
inline constexpr std::size_t pose_block_size = 0x70;
using PoseBlock = std::array<std::uint8_t, pose_block_size>;
inline constexpr std::size_t written_state_size = 0xA0;
using WrittenState = std::array<std::uint8_t, written_state_size>;
inline constexpr Field<std::uint32_t> layer_id{0x00};
inline constexpr Field<std::uint32_t> flags{0x20};
inline constexpr Field<std::uint32_t> placed_fields{0x24};
inline constexpr Field<std::int32_t> depth{0x28};
inline constexpr Field<std::uintptr_t> character{0x2C};
inline constexpr Field<std::uintptr_t> camera{0x30};
inline constexpr Field<std::uintptr_t> parent{0x34};
inline constexpr Field<std::uintptr_t> first_child{0x38};
inline constexpr Field<std::uintptr_t> next{0x40};
inline constexpr Field<std::uint16_t> frame{0x58};
inline constexpr Field<PoseBlock> pose_block{0x60};
inline constexpr Field<WrittenState> written_state{0x60};
inline constexpr Field<std::array<float, 3>> anchor{0x60};
inline constexpr Field<std::uint8_t> matrix_identity{0x6C};
inline constexpr Field<std::uint8_t> has_anchor{0x6D};
inline constexpr Field<afp_pose::Matrix3d> matrix{0x70};
inline constexpr Field<afp_pose::ColorTransform> color{0xB0};
inline constexpr Field<std::uint32_t> stream{0x118};
inline constexpr Field<std::uint32_t> id{0x11C};
}

namespace tags {
inline constexpr std::uintptr_t of_sprite = 0x0C;
inline constexpr std::uintptr_t of_stream = 0x44;
}

}
