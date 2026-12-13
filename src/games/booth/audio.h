#pragma once

#include <string>

namespace dilemma::booth::audio {

void install_asio(const std::string& device, double offset_ms);
[[nodiscard]] bool song_locked();

}
