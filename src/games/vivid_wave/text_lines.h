#pragma once

#include <cstdint>

namespace dilemma::vivid_wave::text_lines {

[[nodiscard]] std::uint32_t vertices(std::uintptr_t font);
void remove_from(std::uintptr_t font, std::uint32_t first_vertex);

}
