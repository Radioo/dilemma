#pragma once

#include "core/output_pairs.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

namespace dilemma::asio_output {

constexpr double sample_rate = 44100.0;

using Render = std::function<void(float* interleaved, std::size_t frames, std::int64_t audible_qpc)>;
using Log = std::function<void(const std::string& line)>;

struct Request {
    std::string driver_name;
    int outputs = output_pairs::stereo_outputs;
    int separate_channels = output_pairs::stereo_outputs;
};

struct Opened {
    int outputs = 0;
    int channels = 0;
    long frames = 0;
};

[[nodiscard]] Opened open(const Request& request, Render render, const Log& log);
void set_gains(const output_pairs::PairGains& gains);

}
