#pragma once

#include "core/memory.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::booth::music_select {

inline constexpr std::size_t list_capacity = 256;

inline constexpr Field<std::int32_t> shown_count{0x0C};
inline constexpr Field<std::int32_t> song_count{0x10};
inline constexpr Field<std::int32_t> cursor{0x14};
inline constexpr Field<std::array<std::uint32_t, list_capacity>> song_rows{0x18};
inline constexpr Field<std::array<std::uint8_t, list_capacity>> lobby_songs{0x434};
inline constexpr Field<std::int32_t> difficulty{0x5CC};
inline constexpr Field<std::int32_t> sort_arc{0x5F8};
inline constexpr Field<std::int32_t> sort_arc_state{0x62C};

}
