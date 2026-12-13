#pragma once

#include "features/play_offsets.h"

#include <cstdint>
#include <optional>

namespace dilemma::profile_offsets {

void append(std::uintptr_t node_create, int request);
void read(std::uintptr_t search, std::uintptr_t node_refer, int response);
void remember(const play_offsets::Values& values);
[[nodiscard]] std::optional<play_offsets::Values> take_loaded();

}
