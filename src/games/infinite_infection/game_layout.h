#pragma once

#include "core/keypad_presses.h"
#include "core/memory.h"
#include "hook/game_module.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::infinite_infection::layout {

namespace globals {
inline constexpr game::Global<std::uintptr_t> card_unit_device{0x3398D74};
inline constexpr game::Global<std::uintptr_t> credit_results{0x5BD34F4};
inline constexpr game::Global<std::int32_t> song_position_ms{0x189268};
inline constexpr game::Global<std::int32_t> result_chain_count{0x171730};
inline constexpr game::Global<std::int32_t> result_near_count{0x171738};
inline constexpr game::Global<std::uintptr_t> sound_system{0x63962F0};
inline constexpr game::Global<std::int32_t> scene{0x16EE9C};
inline constexpr std::uintptr_t game_work = 0x63C3F08;
inline constexpr std::uintptr_t direct_sound_create8_import = 0x12F008;
inline constexpr std::uintptr_t amp_volume_import = 0x12F518;
inline constexpr std::uintptr_t log_body_misc_import = 0x12F714;
inline constexpr game::Global<std::uintptr_t> property_search_import{0x12F6F0};
inline constexpr game::Global<std::uintptr_t> property_node_create_import{0x12F6CC};
inline constexpr game::Global<std::uintptr_t> property_node_refer_import{0x12F6EC};
}

namespace game_work {
inline constexpr Field<std::uint8_t> song_playing{0xEC};
}

namespace sound_system {
inline constexpr Field<std::uintptr_t> device{0x00};
}

namespace cGameSceneWork {
inline constexpr Field<std::uint8_t> judgements_closed{0x150};
}

namespace game_hud {
inline constexpr Field<std::uintptr_t> song_panel{0x08};
inline constexpr Field<std::uintptr_t> hi_speed_box{0x74};
inline constexpr Field<std::int32_t> phase{0x264};
}

namespace cLcHiSpeed {
inline constexpr Field<std::uintptr_t> panel{0x08};
}

namespace credit_results {
inline constexpr Field<std::int32_t> tracks{0x838};
}

namespace CIODeviceBase {
inline constexpr Field<std::uint8_t> started{0x04};
}

namespace CCardUnitDevice {
inline constexpr Field<std::uint8_t> reader_initialized{0x0C};
inline constexpr Field<KeypadBytes> keys_held{0x48};
inline constexpr Field<KeypadBytes> keys_at_last_poll{0x54};
inline constexpr Field<KeypadBytes> keys_pressed{0x60};
}

namespace result_display {
inline constexpr Field<std::uintptr_t> counts_panel{0x40};
}

namespace BM2DLayer {
inline constexpr Field<std::int32_t> afp_layer{0x04};
}

}
