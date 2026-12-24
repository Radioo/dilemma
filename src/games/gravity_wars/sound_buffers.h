#pragma once

#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::sound_buffers {

[[nodiscard]] std::uintptr_t samples_to_fill(std::uintptr_t slot, std::size_t size);
[[nodiscard]] bool install();

}
