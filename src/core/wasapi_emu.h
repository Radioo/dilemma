#pragma once

#include <cstddef>
#include <cstdint>
#include <optional>

struct IMMDeviceEnumerator;

namespace dilemma::wasapi_emu {

struct Format {
    int channels = 0;
    long frames = 0;
};

[[nodiscard]] IMMDeviceEnumerator* create_enumerator(const Format& format);
void render(float* interleaved, std::size_t frames, std::int64_t audible_qpc);
[[nodiscard]] std::optional<std::int64_t> mixed_end_qpc();

}
