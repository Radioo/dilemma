#include "games/vivid_wave/audio.h"

#include "core/asio_output.h"
#include "core/memory.h"
#include "core/output_pairs.h"
#include "core/song_position.h"
#include "core/units.h"
#include "core/wasapi_emu.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <windows.h>

#include <mmdeviceapi.h>
#include <objbase.h>

#include <cmath>
#include <cstdint>
#include <optional>

namespace dilemma::vivid_wave::audio {

namespace {

using OpenDevice = bool(__fastcall*)(void* sound_manager, int device_format);
using CoCreateInstanceFn = HRESULT(WINAPI*)(REFCLSID, LPUNKNOWN, DWORD, REFIID, LPVOID*);

constexpr int exclusive_stereo = 2;
constexpr int exclusive_six_channels = 3;

constexpr std::uintptr_t co_create_instance_import = 0x67C4F0;
constexpr PointerSite open_device_slot{0x743548, 0x2719B0};
constexpr CodeSite song_position_read{0x53F6A8, {0x83, 0xC0, 0xE4, 0x0F, 0x45}};

asio_output::Request g_request;
std::int32_t g_offset_ms = 0;
std::optional<asio_output::Opened> g_opened;
OpenDevice g_open_device = nullptr;
CoCreateInstanceFn g_co_create_instance = nullptr;
safetyhook::MidHook g_song_position_read;
song_position::HeardStart g_heard_start;

asio_output::Opened open_asio()
{
    const asio_output::Opened opened = asio_output::open(g_request, wasapi_emu::render, game_log::write);
    game_log::write(opened.outputs > 0 ? "audio: WASAPI replaced, playing through ASIO"
                                       : "audio: ASIO could not be opened, using WASAPI");
    return opened;
}

bool __fastcall open_device(void* sound_manager, int device_format)
{
    if (!g_opened) {
        g_opened = open_asio();
    }
    if (g_opened->outputs > 0) {
        device_format = g_opened->channels > output_pairs::stereo_outputs ? exclusive_six_channels : exclusive_stereo;
    }
    return g_open_device(sound_manager, device_format);
}

HRESULT WINAPI co_create_instance(REFCLSID clsid, LPUNKNOWN outer, DWORD context, REFIID iid, LPVOID* object)
{
    if (clsid == __uuidof(MMDeviceEnumerator) && g_opened && g_opened->outputs > 0) {
        *object = wasapi_emu::create_enumerator({.channels = g_opened->channels, .frames = g_opened->frames});
        return S_OK;
    }
    return g_co_create_instance(clsid, outer, context, iid, object);
}

double milliseconds(std::int64_t qpc)
{
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    return static_cast<double>(qpc) * units::milliseconds_per_second / static_cast<double>(frequency.QuadPart);
}

double now_ms()
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return milliseconds(now.QuadPart);
}

void on_song_position_read(safetyhook::Context& ctx)
{
    const std::optional<std::int64_t> mixed_end = wasapi_emu::mixed_end_qpc();
    const auto mixed_ms = static_cast<std::int32_t>(ctx.rax);
    if (!mixed_end || mixed_ms <= 0) {
        return;
    }
    const double start_heard_ms = g_heard_start.steady(milliseconds(*mixed_end) - mixed_ms, mixed_ms);
    const std::int32_t shift = g_offset_ms + song_position::output_shift_ms(start_heard_ms + mixed_ms - now_ms());
    ctx.rax = static_cast<std::uint32_t>(song_position::heard_ms(mixed_ms, shift));
}

}

bool install_asio(const Config& config)
{
    if (!game::matches(open_device_slot) || !game::matches(song_position_read)) {
        return false;
    }
    g_request = {.driver_name = config.asio_device,
        .outputs = config.asio_outputs,
        .separate_channels = output_pairs::separate_channels};
    g_offset_ms = static_cast<std::int32_t>(std::lround(config.audio_offset_ms));
    g_open_device = game::Function<OpenDevice>{open_device_slot.target_rva}.get();
    const std::uintptr_t import = game::address(co_create_instance_import);
    g_co_create_instance = read<CoCreateInstanceFn>(import);
    game::replace_import(import, &co_create_instance);
    g_song_position_read = game::mid_hook_at(song_position_read, on_song_position_read);
    return g_song_position_read && game::replace_pointer(open_device_slot, &open_device);
}

}
