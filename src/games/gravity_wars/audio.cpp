#include "games/gravity_wars/audio.h"

#include "features/asio_device.h"

namespace dilemma::gravity_wars::audio {

namespace {

constexpr asio_device::Layout device_layout{
    .direct_sound_create8_import = 0x26901C,
    .amp_volume_import = 0x2695D4,
    .sound_system = 0x8798518,
};

}

void install_asio(const Config& config)
{
    asio_device::install(config, device_layout);
}

}
