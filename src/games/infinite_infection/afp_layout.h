#pragma once

#include "core/memory.h"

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
}

namespace module {
inline constexpr Field<std::uint32_t> current_stream{0x1C534C};
inline constexpr Field<std::uint32_t> current_layer{0x1C5350};
inline constexpr Field<std::uint8_t> export_flag{0x1C535C};
}

namespace object {
inline constexpr std::uint32_t script_created = 0x2;
inline constexpr std::uint32_t dead = 0x4;
inline constexpr Field<std::uint32_t> layer_id{0x00};
inline constexpr Field<std::uint32_t> flags{0x20};
inline constexpr Field<std::uintptr_t> character{0x2C};
inline constexpr Field<std::uintptr_t> parent{0x34};
inline constexpr Field<std::uintptr_t> first_child{0x38};
inline constexpr Field<std::uintptr_t> next{0x40};
inline constexpr Field<std::uint32_t> id{0x11C};
}

namespace image_info {
inline constexpr std::size_t size = 48;
inline constexpr Field<std::int32_t> width{0x14};
inline constexpr Field<std::int32_t> height{0x18};
}

}
