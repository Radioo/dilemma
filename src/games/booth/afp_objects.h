#pragma once

#include "core/afp_math.h"

#include <windows.h>

#include <cstdint>
#include <optional>

namespace dilemma::booth::afp_objects {

bool install(HMODULE libafp);
[[nodiscard]] bool valid(int clip);
[[nodiscard]] std::optional<int> parent(int clip);
[[nodiscard]] std::uintptr_t object_of(int clip);
[[nodiscard]] int clip_of(std::uintptr_t object);
[[nodiscard]] afp_math::Matrix local_matrix(std::uintptr_t object);
[[nodiscard]] afp_math::Color color_of(std::uintptr_t object);
[[nodiscard]] bool is_shown(std::uintptr_t object);

}
