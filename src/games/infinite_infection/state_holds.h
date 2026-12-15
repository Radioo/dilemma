#pragma once

#include <cstdint>

namespace dilemma::infinite_infection::state_holds {

[[nodiscard]] bool runs_on_both_updates(std::uintptr_t state);

}
