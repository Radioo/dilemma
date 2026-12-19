#pragma once

#include <cstdint>

namespace dilemma::booth::scene_base {

bool install();
[[nodiscard]] bool keeps_last_picture(std::uint64_t update);

}
