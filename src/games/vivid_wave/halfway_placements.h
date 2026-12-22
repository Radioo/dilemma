#pragma once

#include <cstddef>
#include <cstdint>

namespace dilemma::vivid_wave::halfway_placements {

[[nodiscard]] bool install();
void start_frame();
void forget_freed(std::uintptr_t block, std::size_t size);
void show_half_a_frame_ahead();

}
