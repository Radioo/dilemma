#pragma once

#include "core/memory.h"
#include "features/afp_pose_reads.h"

#include <array>
#include <cstdint>

namespace dilemma::booth::afp_layout {

namespace code {
inline constexpr CodeSite layer_draw_frame{0x7C70, {0x57, 0x56, 0x55, 0x53, 0x81}};
inline constexpr CodeSite object_init{0x23E90, {0x55, 0x8B, 0x6C, 0x24, 0x08}};
inline constexpr CodeSite stream_data{0x9CB0, {0xFF, 0x74, 0x24, 0x08, 0xFF}};
inline constexpr CodeSite tag_character_id{0xA3B0, {0x57, 0x8B, 0x7C, 0x24, 0x08}};
inline constexpr CodeSite clip_lookup{0xC1068, {0x55, 0x8B, 0x4C, 0x24, 0x08}};
inline constexpr afp_pose_reads::Query pose_query{.layer_entered{0xC477F, {0x8B, 0x4C, 0x24, 0x18, 0x8D}},
    .mode_on_stack = 0x18,
    .clip_register = afp_pose_reads::ClipRegister::edi,
    .answered{0xC4D45, {0x55, 0xE8, 0x51, 0x50, 0xF4}},
    .current_layer{0x11A364}};
inline constexpr CodeSite clip_write{0xC6491, {0x8B, 0x4C, 0x24, 0x20, 0x8D}};
inline constexpr CodeSite clip_id_of{0xC0F64, {0x57, 0x56, 0x55, 0x53, 0x8B}};
}

namespace module {
inline constexpr Field<std::uint16_t> clip_count{0x11AA00};
inline constexpr Field<std::uintptr_t> clip_table{0x11AA04};
}

namespace layer {
inline constexpr Field<std::uint32_t> attributes{0x00};
inline constexpr Field<std::uint32_t> flags{0x18};
inline constexpr Field<float> speed{0x2C};
inline constexpr Field<float> fps{0x30};
inline constexpr Field<float> accumulator{0x38};
inline constexpr Field<std::array<float, 6>> matrix{0x6C};
inline constexpr Field<std::uintptr_t> color{0x94};
inline constexpr Field<std::uintptr_t> root_clip{0xA4};
}

namespace object {
inline constexpr std::uint32_t dead = 0x4;
inline constexpr Field<std::uint32_t> layer_id{0x00};
inline constexpr Field<std::uint32_t> stream{0x20};
inline constexpr Field<std::uint32_t> flags{0x24};
inline constexpr Field<std::uint32_t> timeline{0x28};
inline constexpr Field<std::int32_t> depth{0x3C};
inline constexpr Field<std::array<float, 6>> matrix{0x44};
inline constexpr Field<std::array<float, 2>> anchor{0x6C};
inline constexpr Field<std::uintptr_t> color{0x74};
inline constexpr Field<std::uintptr_t> matrix3d{0x78};
inline constexpr Field<std::uintptr_t> camera{0x7C};
inline constexpr Field<std::uint16_t> frame{0x8C};
inline constexpr Field<std::uintptr_t> first_child{0x9C};
inline constexpr Field<std::uintptr_t> character{0xA0};
inline constexpr Field<std::uintptr_t> parent{0xAC};
inline constexpr Field<std::uintptr_t> next{0xB4};
}

namespace tags {
inline constexpr std::uintptr_t of_sprite = 0x04;
inline constexpr std::uintptr_t of_stream = 0x38;
}

}
