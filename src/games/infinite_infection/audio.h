#pragma once

#include <string>

namespace dilemma::infinite_infection::audio {

void install_asio(const std::string& device, double offset_ms);
[[nodiscard]] int device_offset_ms();

}
