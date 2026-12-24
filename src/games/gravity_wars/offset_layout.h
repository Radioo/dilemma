#pragma once

#include "core/memory.h"
#include "features/play_offsets.h"
#include "games/gravity_wars/edition.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::gravity_wars::offset_layout {

namespace globals {

inline constexpr PerEdition<game::Global<std::uintptr_t>> card_unit_device{
    .gravity_wars{0x3529580}, .heavenly_haven{0x35BD6B8}};
inline constexpr PerEdition<game::Global<std::uintptr_t>> credit_results{
    .gravity_wars{0x8144304}, .heavenly_haven{0x81CD434}};
inline constexpr PerEdition<game::Global<std::int32_t>> song_position_ms{
    .gravity_wars{0x3174C0}, .heavenly_haven{0x3A1D78}};
inline constexpr PerEdition<game::Global<double>> machine_draw_offset{
    .gravity_wars{0x8143D10}, .heavenly_haven{0x81CCE20}};
inline constexpr PerEdition<game::Global<double>> monitor_draw_offset{
    .gravity_wars{0x8143D18}, .heavenly_haven{0x81CCE28}};
inline constexpr PerEdition<game::Global<double>> player_draw_offset{
    .gravity_wars{0x8143D20}, .heavenly_haven{0x81CCE30}};
inline constexpr PerEdition<game::Global<double>> draw_offset{.gravity_wars{0x8143D28}, .heavenly_haven{0x81CCE38}};
inline constexpr PerEdition<std::uintptr_t> sprite_pool{.gravity_wars = 0x828C258, .heavenly_haven = 0x82CE4B8};
inline constexpr game::Global<std::uintptr_t> change_sprite_in_gravity_wars{0x26969C};
inline constexpr PerEdition<game::Global<std::uintptr_t>> property_node_create_import{
    .gravity_wars{0x2697D8}, .heavenly_haven{0x2D27FC}};
inline constexpr PerEdition<game::Global<std::uintptr_t>> property_node_refer_import{
    .gravity_wars{0x269814}, .heavenly_haven{0x2D2830}};
inline constexpr PerEdition<game::Global<std::uintptr_t>> property_search_import{
    .gravity_wars{0x269818}, .heavenly_haven{0x2D2834}};

}

namespace credit_results {
inline constexpr PerEdition<Field<std::int32_t>> tracks{.gravity_wars{0xA78}, .heavenly_haven{0x1064}};
}

namespace CCardUnitDevice {
inline constexpr Field<dilemma::play_offsets::Keypad> keys_held{0x48};
}

namespace game_hud {
inline constexpr PerEdition<Field<std::int32_t>> phase{.gravity_wars{0x290}, .heavenly_haven{0x2A0}};
}

namespace cLcHiSpeed {
inline constexpr Field<std::uintptr_t> panel{0x08};
inline constexpr PerEdition<Field<std::uintptr_t>> hud{.gravity_wars{0x20}, .heavenly_haven{0x24}};
inline constexpr PerEdition<Field<std::int32_t>> number_right{.gravity_wars{0x34}, .heavenly_haven{0x38}};
inline constexpr PerEdition<Field<std::int32_t>> number_top{.gravity_wars{0x38}, .heavenly_haven{0x3C}};
inline constexpr PerEdition<Field<std::uint8_t>> number_shown{.gravity_wars{0x55}, .heavenly_haven{0x59}};
inline constexpr PerEdition<Field<std::int32_t>> digit_pitch{.gravity_wars{0x58}, .heavenly_haven{0x5C}};
inline constexpr PerEdition<std::uintptr_t> timing_color{.gravity_wars = 0x64, .heavenly_haven = 0x68};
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
inline constexpr std::uintptr_t set_added_color_slot = 0x50;
inline constexpr std::uintptr_t set_scale_slot = 0x60;
inline constexpr std::uintptr_t set_order_slot = 0x74;
}

}
