#include "games/gravity_wars/audio.h"

#include "features/asio_device.h"
#include "games/gravity_wars/edition.h"

namespace dilemma::gravity_wars::audio {

namespace {

constexpr PerEdition<asio_device::Layout> device_layout{
    .gravity_wars{
        .direct_sound_create8_import = 0x26901C,
        .amp_volume_import = 0x2695D4,
        .sound_system = 0x8798518,
    },
    .heavenly_haven{
        .direct_sound_create8_import = 0x2D201C,
        .amp_volume_import = 0x2D25EC,
        .sound_system = 0x87E3798,
    },
};

}

void install_asio(const Config& config)
{
    asio_device::install(config, *device_layout);
}

}
