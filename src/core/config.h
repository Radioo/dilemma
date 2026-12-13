#pragma once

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
    double audio_offset_ms = 0.0;
};

[[nodiscard]] Config load_config(const std::filesystem::path& ini);

}
