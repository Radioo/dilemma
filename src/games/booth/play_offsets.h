#pragma once

#include <cstdint>

namespace dilemma::booth::play_offsets {

bool install();
void update(std::uintptr_t hud);
[[nodiscard]] int audio_ms();

}
