#pragma once

#include "core/menu_poses.h"

#include <windows.h>

#include <cstdint>
#include <optional>

namespace dilemma::vivid_wave::sprite_points {

bool install(HMODULE afp_core);
void place(std::uint32_t layer, const menu_poses::Point& point);
[[nodiscard]] std::optional<menu_poses::Point> point_of(std::uint32_t clip);

}
