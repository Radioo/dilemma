#pragma once

#include "core/keypad_presses.h"
#include "core/memory.h"
#include "hook/game_module.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::booth::layout {

using RenderFrameFn = int(__stdcall*)(int app);
using BitmapInfoFn = bool(__cdecl*)(std::uint32_t* id, int* texture_width, int* texture_height, float* u0, float* u1,
    float* v0, float* v1, const char* name);

namespace functions {
inline constexpr game::Function<RenderFrameFn> main_render_frame{0x1D90};
inline constexpr game::Function<BitmapInfoFn> bitmap_info{0x96FA0};
}

namespace globals {
inline constexpr game::Global<std::uint8_t> gameplay{0x5125E3D};
inline constexpr game::Global<std::int64_t> limiter_period{0x10BB18};
inline constexpr game::Global<std::uint8_t> half_rate{0x5432786};
inline constexpr game::Global<std::int32_t> profiler_markers{0x54AE300};
inline constexpr game::Global<std::uint32_t> draw_sprite_count{0x54C02B4};
inline constexpr game::Global<std::uint32_t> mc_ref_count{0x55012F8};
inline constexpr game::Global<std::uintptr_t> sound_device{0x552D264};
inline constexpr game::Global<std::uintptr_t> card_unit_device{0x331206C};
inline constexpr game::Global<std::int32_t> scene{0xF1D24};
inline constexpr std::uintptr_t game_work = 0x552F1C8;
inline constexpr std::uintptr_t glyph_list = 0x54B70F8;
inline constexpr std::uintptr_t direct_sound_create8_import = 0xC2008;
inline constexpr std::uintptr_t amp_volume_import = 0xC2498;
inline constexpr std::uintptr_t log_body_misc_import = 0xC26D0;
inline constexpr game::Global<std::uintptr_t> property_search_import{0xC268C};
inline constexpr game::Global<std::uintptr_t> property_node_create_import{0xC266C};
inline constexpr game::Global<std::uintptr_t> property_node_refer_import{0xC2680};
}

namespace game_work {
inline constexpr Field<std::int32_t> hi_speed{0x7C};
inline constexpr Field<std::uint8_t> song_playing{0x80};
inline constexpr Field<std::int64_t> start_qpc{0xA0};
}

namespace game_hud {
inline constexpr Field<std::uintptr_t> matching_panel{0x30};
inline constexpr Field<std::uintptr_t> song_panel{0x40};
inline constexpr Field<std::int32_t> bpm{0x178};
inline constexpr Field<std::int32_t> track{0x1A4};
inline constexpr Field<std::int32_t> phase{0x468};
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

namespace BM2DLayer {
inline constexpr Field<std::int32_t> afp_layer{0x04};
}

namespace glyph_list {
inline constexpr std::size_t priorities = 101;
inline constexpr std::size_t vertex_bytes = 168;
inline constexpr std::size_t entry_bytes = 24;
inline constexpr Field<std::uintptr_t> vertices{0x04};
inline constexpr Field<std::uintptr_t> entries{0x0C};
inline constexpr Field<std::uintptr_t> counts{0x10};
}

}
