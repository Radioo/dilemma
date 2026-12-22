#pragma once

#include <windows.h>

#include <cstddef>
#include <cstdint>

namespace dilemma::vivid_wave::room_slides {

bool install(HMODULE afp_core);
void start_frame();
void forget_freed(std::uintptr_t block, std::size_t size);
void show_half_a_frame_ahead();
void show_frame_again();

}
