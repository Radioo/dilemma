#pragma once

#include "core/memory.h"

#include <cstdint>

namespace dilemma::vivid_wave::sprite_layout {

inline constexpr Field<std::uint32_t> layer{0x8};
inline constexpr Field<std::uint32_t> clip{0x210};
inline constexpr Field<std::uint32_t> clip_of_handle{0x200};

}
