#pragma once

#include "core/config.h"

#include <cstdint>

namespace dilemma::asio_device {

struct Layout {
    std::uintptr_t direct_sound_create8_import;
    std::uintptr_t amp_volume_import;
    std::uintptr_t sound_system;
};

void install(const Config& config, const Layout& layout);
[[nodiscard]] int offset_ms();

}
