#pragma once

#include "core/config.h"

namespace dilemma::booth::audio {

void install_asio(const Config& config);
[[nodiscard]] bool song_locked();

}
