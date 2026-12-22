#pragma once

#include <cstdint>

namespace dilemma::gravity_wars::chart_effects {

[[nodiscard]] bool install();
void show_halfway(std::uintptr_t play);
void undo_before_next_frame();

}
