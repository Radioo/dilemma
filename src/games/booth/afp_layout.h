#pragma once

#include "core/memory.h"

#include <array>
#include <cstdint>

namespace dilemma::booth::afp_layout {

namespace code {
inline constexpr CodeSite layer_advance{0x6F3C, {0x57, 0x56, 0x55, 0x53, 0x83}};
inline constexpr CodeSite layer_draw_frame{0x7C70, {0x57, 0x56, 0x55, 0x53, 0x81}};
inline constexpr CodeSite object_init{0x23E90, {0x55, 0x8B, 0x6C, 0x24, 0x08}};
inline constexpr CodeSite clip_goto_frame{0x25C1C, {0x57, 0x56, 0x55, 0x53, 0x8B}};
inline constexpr CodeSite clip_set_frame_direct{0x25BEC, {0x57, 0x56, 0x8B, 0x7C, 0x24}};
inline constexpr CodeSite layer_clear{0x15BC, {0x53, 0x8B, 0x5C, 0x24, 0x08}};
inline constexpr CodeSite clip_flags_update{0x26A1A, {0xF7, 0xC2, 0x81, 0x00, 0x00}};
inline constexpr CodeSite clip_tree_clear_new{0x32EBC, {0x56, 0x8B, 0x54, 0x24, 0x08}};
inline constexpr CodeSite clip_lookup{0xC1068, {0x55, 0x8B, 0x4C, 0x24, 0x08}};
inline constexpr CodeSite clip_id_of{0xC0F64, {0x57, 0x56, 0x55, 0x53, 0x8B}};
}

namespace module {
inline constexpr Field<std::uintptr_t> advancing_layer{0x11A364};
inline constexpr Field<std::uint16_t> clip_count{0x11AA00};
inline constexpr Field<std::uintptr_t> clip_table{0x11AA04};
}

namespace layer {
inline constexpr std::uint32_t frozen = 0x40;
inline constexpr Field<std::uint32_t> attributes{0x00};
inline constexpr Field<std::uint32_t> id{0x14};
inline constexpr Field<float> speed{0x2C};
inline constexpr Field<float> fps{0x30};
inline constexpr Field<float> accumulator{0x38};
inline constexpr Field<std::int8_t> frame_step{0x2A};
inline constexpr Field<std::array<float, 6>> matrix{0x6C};
inline constexpr Field<std::uintptr_t> color{0x94};
inline constexpr Field<std::uintptr_t> root_clip{0xA4};
}

namespace object {
inline constexpr std::uint32_t dead = 0x4;
inline constexpr std::uint32_t just_created = 0x80;
inline constexpr std::uint32_t script_controlled = 0x40000;
inline constexpr Field<std::uint32_t> layer_id{0x00};
inline constexpr Field<std::uint32_t> flags{0x24};
inline constexpr Field<std::int32_t> depth{0x3C};
inline constexpr Field<std::array<float, 6>> matrix{0x44};
inline constexpr Field<std::array<float, 2>> anchor{0x6C};
inline constexpr Field<std::uintptr_t> color{0x74};
inline constexpr Field<std::uintptr_t> matrix3d{0x78};
inline constexpr Field<std::uintptr_t> camera{0x7C};
inline constexpr Field<std::uint16_t> frame{0x8C};
inline constexpr Field<std::uintptr_t> first_child{0x9C};
inline constexpr Field<std::uint32_t> character{0xA0};
inline constexpr Field<std::uintptr_t> parent{0xAC};
inline constexpr Field<std::uintptr_t> next{0xB4};
}

namespace camera {
inline constexpr Field<float> fov{0x04};
inline constexpr Field<std::array<float, 6>> fields{0x08};
}

}
