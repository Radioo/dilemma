#pragma once

#include <cstdint>

namespace dilemma::booth::frame_loop {

[[nodiscard]] bool game_matches();
[[nodiscard]] bool full_rate();
[[nodiscard]] std::uint64_t updates();
void install(bool afp_interpolation);

}
