#pragma once

#include <windows.h>

#include <cstdint>

namespace dilemma::gravity_wars::lane_halfway {

[[nodiscard]] bool install(HMODULE libafp);
void begin(std::uintptr_t play);
void end();
void undo_before_next_frame();

}
