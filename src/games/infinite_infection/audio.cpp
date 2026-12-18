#include "games/infinite_infection/audio.h"

#include "core/asio_output.h"
#include "core/dsound_emu.h"
#include "core/output_pairs.h"
#include "features/amp_volume.h"
#include "games/infinite_infection/game_layout.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <windows.h>

#include <dsound.h>

#include <cmath>
#include <cstdint>

namespace dilemma::infinite_infection::audio {

namespace {

using DirectSoundCreate8Fn = HRESULT(WINAPI*)(LPCGUID device, LPDIRECTSOUND8* out, LPUNKNOWN outer);

asio_output::Request g_request;
int g_offset_ms = 0;
bool g_opened = false;
DirectSoundCreate8Fn g_real_direct_sound_create8 = nullptr;

HRESULT WINAPI asio_direct_sound_create8(LPCGUID device, LPDIRECTSOUND8* out, LPUNKNOWN outer)
{
    IDirectSound8* emulated = dsound_emu::create_device();
    const int outputs = asio_output::open(g_request, dsound_emu::render, game_log::write);
    if (outputs > 0) {
        game_log::write("audio: DirectSound replaced, mixing to ASIO");
        g_opened = true;
        if (outputs == output_pairs::all_outputs) {
            amp_volume::mix_in_software(layout::globals::amp_volume_import);
        }
        *out = emulated;
        return DS_OK;
    }
    game_log::write("audio: ASIO could not be opened, using DirectSound");
    return g_real_direct_sound_create8(device, out, outer);
}

bool sound_started()
{
    const std::uintptr_t system = layout::globals::sound_system.get();
    return system != 0 && layout::sound_system::device.get(system) != 0;
}

}

void install_asio(const Config& config)
{
    if (sound_started()) {
        game_log::write("audio: too late, ASIO output not installed");
        return;
    }
    g_request = {.driver_name = config.asio_device, .outputs = config.asio_outputs};
    g_offset_ms = static_cast<int>(std::lround(config.audio_offset_ms));
    const std::uintptr_t slot = game::address(layout::globals::direct_sound_create8_import);
    g_real_direct_sound_create8 = read<DirectSoundCreate8Fn>(slot);
    game::replace_import(slot, &asio_direct_sound_create8);
}

int device_offset_ms()
{
    return g_opened ? g_offset_ms : 0;
}

}
