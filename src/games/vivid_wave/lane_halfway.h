#pragma once

#include <windows.h>

#include <cstdint>

namespace dilemma::vivid_wave::lane_halfway {

[[nodiscard]] bool install(HMODULE afp_core);
void begin(std::uintptr_t play);
void end();
void undo_before_next_frame();

}
