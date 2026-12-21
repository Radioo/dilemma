#pragma once

#include "core/memory.h"
#include "features/play_offsets.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::gravity_wars::offset_layout {

namespace globals {

inline constexpr game::Global<std::uintptr_t> card_unit_device{0x3529580};
inline constexpr game::Global<std::uintptr_t> credit_results{0x8144304};
inline constexpr game::Global<std::int32_t> song_position_ms{0x3174C0};
inline constexpr game::Global<double> machine_draw_offset{0x8143D10};
inline constexpr game::Global<double> monitor_draw_offset{0x8143D18};
inline constexpr game::Global<double> player_draw_offset{0x8143D20};
inline constexpr game::Global<double> draw_offset{0x8143D28};
inline constexpr std::uintptr_t sprite_pool = 0x828C258;
inline constexpr game::Global<std::uintptr_t> change_sprite_import{0x26969C};
inline constexpr game::Global<std::uintptr_t> property_node_create_import{0x2697D8};
inline constexpr game::Global<std::uintptr_t> property_node_refer_import{0x269814};
inline constexpr game::Global<std::uintptr_t> property_search_import{0x269818};

}

namespace credit_results {
inline constexpr Field<std::int32_t> tracks{0xA78};
}

namespace CCardUnitDevice {
inline constexpr Field<dilemma::play_offsets::Keypad> keys_held{0x48};
}

namespace game_hud {
inline constexpr Field<std::int32_t> phase{0x290};
}

namespace cLcHiSpeed {
inline constexpr Field<std::uintptr_t> panel{0x08};
inline constexpr Field<std::uintptr_t> hud{0x20};
inline constexpr Field<std::int32_t> number_right{0x34};
inline constexpr Field<std::int32_t> number_top{0x38};
inline constexpr Field<std::uint8_t> number_shown{0x55};
inline constexpr Field<std::int32_t> digit_pitch{0x58};
inline constexpr std::uintptr_t timing_color = 0x64;
}

namespace BM2DLayer {
inline constexpr std::uintptr_t priority_slot = 0x9C;
}

namespace CSprite {
inline constexpr Field<std::int32_t> afp_layer{0x04};
inline constexpr std::uintptr_t release_slot = 0x0C;
inline constexpr std::uintptr_t set_visible_slot = 0x10;
inline constexpr std::uintptr_t set_position_slot = 0x20;
inline constexpr std::uintptr_t set_color_slot = 0x48;
inline constexpr std::uintptr_t set_scale_slot = 0x60;
inline constexpr std::uintptr_t set_order_slot = 0x74;
}

}
