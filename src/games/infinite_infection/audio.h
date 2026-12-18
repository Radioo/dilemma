#pragma once

#include "core/config.h"

namespace dilemma::infinite_infection::audio {

void install_asio(const Config& config);
[[nodiscard]] int device_offset_ms();

}
