#pragma once

#include <cstdint>

namespace dilemma::afp_layers {

[[nodiscard]] std::uintptr_t layer_of(std::uintptr_t libafp, std::uint32_t id);

}
