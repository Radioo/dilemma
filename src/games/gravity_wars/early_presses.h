#pragma once

#include <cstdint>

namespace dilemma::gravity_wars::early_presses {

[[nodiscard]] bool install();
void judge_as_next_tick(std::uint32_t pressed);
void judge_as_this_tick();

}
