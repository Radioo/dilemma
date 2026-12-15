#pragma once

#include <cstdint>

namespace dilemma::booth::state_holds {

[[nodiscard]] bool runs_on_both_updates(std::uintptr_t state);

}
