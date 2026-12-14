#pragma once

#include <cstdint>

namespace dilemma::infinite_infection::state_frames {

bool install();
void start_update(std::uint64_t update);
void count_runs_as_frames(bool counting);

}
