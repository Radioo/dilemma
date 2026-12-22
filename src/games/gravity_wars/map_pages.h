#pragma once

#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::map_pages {

[[nodiscard]] bool install();
void start_frame();
void forget_freed(std::uintptr_t block, std::size_t size);
void show_half_a_frame_ahead();
void draw_labels_again();
void show_frame_again();

}
