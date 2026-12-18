#pragma once

#include "core/output_pairs.h"

#include <filesystem>
#include <string>

namespace dilemma {

enum class AudioBackend {
    direct_sound,
    asio
};

struct Config {
    bool fps = true;
    AudioBackend audio_backend = AudioBackend::direct_sound;
    std::string asio_device;
    int asio_outputs = output_pairs::stereo_outputs;
    double audio_offset_ms = 0.0;
    bool release_check = true;
};

[[nodiscard]] Config load_config(const std::filesystem::path& ini);

}
