#pragma once

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::clip_followers {

[[nodiscard]] bool install(HMODULE libafp);
void start_frame();
void forget_freed(std::uintptr_t block, std::size_t size);
void frame_moved();
void show_half_a_frame_ahead();
void show_frame_again();

}
