#pragma once

#include "core/memory.h"

#include <cstdint>

namespace dilemma::vivid_wave::player_settings {

inline constexpr Field<std::int32_t> lane_speed{0x00};
inline constexpr Field<std::int32_t> lane_speed_lock{0x04};
inline constexpr Field<std::int32_t> judgement_place{0x14};
inline constexpr Field<std::int32_t> picture_offset{0x18};

[[nodiscard]] std::uintptr_t address();
[[nodiscard]] int get(const Field<std::int32_t>& field);
void set(const Field<std::int32_t>& field, int value);

}
