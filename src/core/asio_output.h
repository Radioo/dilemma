#pragma once

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

namespace dilemma::asio_output {

constexpr int channels = 2;
constexpr double sample_rate = 44100.0;

using Render = std::function<void(float* interleaved, std::size_t frames, std::int64_t audible_qpc)>;
using Log = std::function<void(const std::string& line)>;

bool open(const std::string& driver_name, Render render, const Log& log);

}
