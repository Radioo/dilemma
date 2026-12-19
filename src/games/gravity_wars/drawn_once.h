#pragma once

#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::drawn_once {

[[nodiscard]] bool install();
void start_frame();
void give_lane_back();
void give_quads_back();
void show_frame_again();
void forget_freed(std::uintptr_t block, std::size_t size);

}
