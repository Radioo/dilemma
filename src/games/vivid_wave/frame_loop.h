#pragma once

#include <cstdint>

namespace dilemma::vivid_wave::frame_loop {

bool install();
[[nodiscard]] std::uint64_t updates();

}
