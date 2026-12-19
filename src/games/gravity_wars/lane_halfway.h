#pragma once

#include <cstdint>

namespace dilemma::gravity_wars::lane_halfway {

[[nodiscard]] bool install();
void begin(std::uintptr_t play);
void end();
void undo_before_next_frame();

}
