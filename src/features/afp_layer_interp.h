#pragma once

#include <windows.h>

#include <cstdint>

namespace dilemma::afp_layer_interp {

using UpdateCount = std::uint64_t (*)();

bool install(HMODULE libafp_module, UpdateCount updates);
void frame_advanced(float dt);

}
