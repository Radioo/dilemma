#pragma once

#include <cstdint>

namespace dilemma::vivid_wave::song_play {

bool install();
[[nodiscard]] std::uintptr_t current();

}
