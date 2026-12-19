#pragma once

#include <windows.h>

#include <cstdint>

namespace dilemma::booth::afp_interp {

bool install(HMODULE libafp_module);
void frame_advanced(float dt);
void layer_moved_by_game(std::uintptr_t root_clip, int steps);

}
