#pragma once

#include <cstdint>

namespace dilemma::afp_clip_params {

[[nodiscard]] bool reads_global_pose(std::uint32_t mode);
[[nodiscard]] bool reads_bounds(std::uint32_t mode);
[[nodiscard]] bool writes_color(std::uint32_t mode);

}
