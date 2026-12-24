#pragma once

#include <cstddef>
#include <optional>
#include <span>

namespace dilemma::two_dx_file {

[[nodiscard]] std::optional<std::span<std::byte>> only_wave(std::span<std::byte> file);

}
