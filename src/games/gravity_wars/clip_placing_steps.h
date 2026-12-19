#pragma once

#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::clip_placing_steps {

[[nodiscard]] bool install();
void start_frame();
void forget_freed(std::uintptr_t block, std::size_t size);
void keep_shown();
void show_half_a_frame_ahead();
void show_frame_again();

}
