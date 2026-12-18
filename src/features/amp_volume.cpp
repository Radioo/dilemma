#include "features/amp_volume.h"

#include "core/asio_output.h"
#include "core/memory.h"
#include "core/output_pairs.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <cstdint>
#include <format>

namespace dilemma::amp_volume {

namespace {

using RequestVolume
    = int(__cdecl*)(std::uint8_t sound, std::uint8_t headphone, std::uint8_t external, std::uint8_t woofer);

constexpr std::uint8_t full_volume = 0;

RequestVolume g_request_volume = nullptr;

int __cdecl request_volume(std::uint8_t sound, std::uint8_t headphone, std::uint8_t external, std::uint8_t woofer)
{
    asio_output::set_gains(
        output_pairs::gains({.sound = sound, .headphone = headphone, .external = external, .woofer = woofer}));
    game_log::write(
        std::format("audio: volume in dB, speakers -{}, woofer -{}, headphones -{}", sound, woofer, headphone));
    return g_request_volume(full_volume, full_volume, external, full_volume);
}

}

void mix_in_software(std::uintptr_t request_import)
{
    const std::uintptr_t slot = game::address(request_import);
    g_request_volume = read<RequestVolume>(slot);
    game::replace_import(slot, &request_volume);
    game_log::write("audio: volume set per output pair, amps at full");
}

}
