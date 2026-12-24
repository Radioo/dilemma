#pragma once

#include "core/afp_pose.h"
#include "core/memory.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::afp_layer_layout {

namespace layer {
inline constexpr std::uint32_t written_flag_bits = 0x4000;
inline constexpr unsigned id_table_shift = 28;
inline constexpr std::uint32_t id_table_mask = 0x7;
inline constexpr std::uint32_t id_slot_mask = 0x1FFFF;
inline constexpr Field<std::uint32_t> attributes{0x00};
inline constexpr Field<std::int32_t> users{0x04};
inline constexpr Field<std::uint32_t> flags{0x08};
inline constexpr Field<std::uint32_t> written_flags{0x08};
inline constexpr Field<std::uint32_t> id{0x18};
inline constexpr Field<float> speed{0x28};
inline constexpr Field<float> fps{0x2C};
inline constexpr Field<float> accumulator{0x34};
inline constexpr Field<afp_pose::Matrix3d> matrix{0x100};
inline constexpr Field<std::uintptr_t> color{0x1A0};
inline constexpr Field<std::uintptr_t> root_clip{0x1A8};
}

namespace object {
inline constexpr std::uint32_t placed_color = 0x1000000;
inline constexpr std::size_t pose_block_size = 0x70;
using PoseBlock = std::array<std::uint8_t, pose_block_size>;
inline constexpr std::size_t written_state_size = 0xA8;
using WrittenState = std::array<std::uint8_t, written_state_size>;
inline constexpr Field<std::uint32_t> flags{0x20};
inline constexpr Field<std::uint32_t> placed_fields{0x24};
inline constexpr Field<std::int32_t> depth{0x28};
inline constexpr Field<std::uintptr_t> character{0x30};
inline constexpr Field<std::uintptr_t> camera{0x38};
inline constexpr Field<std::uintptr_t> parent{0x40};
inline constexpr Field<std::uintptr_t> first_child{0x48};
inline constexpr Field<std::uintptr_t> next{0x58};
inline constexpr Field<std::uint16_t> frame{0x76};
inline constexpr Field<PoseBlock> pose_block{0x80};
inline constexpr Field<WrittenState> written_state{0x80};
inline constexpr Field<afp_pose::Matrix3d> matrix{0x80};
inline constexpr Field<std::array<float, 3>> anchor{0xC0};
inline constexpr Field<std::uint8_t> matrix_identity{0xCC};
inline constexpr Field<std::uint8_t> has_anchor{0xCD};
inline constexpr Field<afp_pose::ColorTransform> color{0xD0};
inline constexpr Field<std::uint32_t> id{0x138};
inline constexpr Field<std::uintptr_t> stream{0x140};
}

namespace tags {
inline constexpr std::uintptr_t of_sprite = 0x18;
inline constexpr std::uintptr_t of_stream = 0x38;
}

}
