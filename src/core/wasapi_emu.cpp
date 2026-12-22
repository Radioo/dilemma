#include "core/wasapi_emu.h"

#include "core/asio_output.h"
#include "core/units.h"

#include <windows.h>

#include <audioclient.h>
#include <mmdeviceapi.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <utility>
#include <vector>

namespace dilemma::wasapi_emu {

namespace {

constexpr double reference_times_per_second = 10'000'000.0;
constexpr double full_scale = 2147483648.0;
constexpr int sample_bits = 32;
constexpr std::int64_t blocks_ahead = 2;

struct Stream {
    Format format;
    std::mutex mutex;
    HANDLE wanted = nullptr;
    HANDLE released = nullptr;
    bool running = false;
    std::vector<std::int32_t> staging;
    std::vector<std::int32_t> ready;
    std::atomic<std::int64_t> audible_qpc{0};
};

Stream& stream()
{
    static Stream instance;
    return instance;
}

double block_seconds()
{
    return static_cast<double>(stream().format.frames) / asio_output::sample_rate;
}

bool plays(const WAVEFORMATEX* format)
{
    return format != nullptr && std::cmp_equal(format->nChannels, stream().format.channels)
        && format->nSamplesPerSec == static_cast<DWORD>(asio_output::sample_rate)
        && format->wBitsPerSample == sample_bits;
}

template <typename Interface> class Shared : public Interface {
public:
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid, void** object) override
    {
        if (object == nullptr) {
            return E_POINTER;
        }
        const bool known = iid == __uuidof(IUnknown) || iid == __uuidof(Interface);
        *object = known ? this : nullptr;
        return known ? S_OK : E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() override { return 1; }
    ULONG STDMETHODCALLTYPE Release() override { return 1; }
};

class RenderClient final : public Shared<IAudioRenderClient> {
public:
    HRESULT STDMETHODCALLTYPE GetBuffer(UINT32 frames, BYTE** data) override
    {
        if (std::cmp_greater(frames, stream().format.frames)) {
            return AUDCLNT_E_BUFFER_TOO_LARGE;
        }
        *data = reinterpret_cast<BYTE*>(stream().staging.data());
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE ReleaseBuffer(UINT32, DWORD flags) override
    {
        const std::scoped_lock lock(stream().mutex);
        if ((flags & AUDCLNT_BUFFERFLAGS_SILENT) != 0) {
            std::ranges::fill(stream().staging, 0);
        }
        stream().ready = stream().staging;
        SetEvent(stream().released);
        return S_OK;
    }
};

class Client final : public Shared<IAudioClient> {
public:
    HRESULT STDMETHODCALLTYPE Initialize(
        AUDCLNT_SHAREMODE mode, DWORD, REFERENCE_TIME, REFERENCE_TIME, const WAVEFORMATEX* format, LPCGUID) override
    {
        return IsFormatSupported(mode, format, nullptr);
    }

    HRESULT STDMETHODCALLTYPE GetBufferSize(UINT32* frames) override
    {
        *frames = static_cast<UINT32>(stream().format.frames);
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetStreamLatency(REFERENCE_TIME* latency) override
    {
        *latency = std::llround(block_seconds() * reference_times_per_second);
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetCurrentPadding(UINT32* frames) override
    {
        *frames = 0;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE IsFormatSupported(
        AUDCLNT_SHAREMODE mode, const WAVEFORMATEX* format, WAVEFORMATEX**) override
    {
        return mode == AUDCLNT_SHAREMODE_EXCLUSIVE && plays(format) ? S_OK : AUDCLNT_E_UNSUPPORTED_FORMAT;
    }

    HRESULT STDMETHODCALLTYPE GetMixFormat(WAVEFORMATEX**) override { return E_NOTIMPL; }

    HRESULT STDMETHODCALLTYPE GetDevicePeriod(REFERENCE_TIME* usual, REFERENCE_TIME* minimum) override
    {
        const REFERENCE_TIME period = std::llround(block_seconds() * reference_times_per_second);
        *usual = period;
        *minimum = period;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE Start() override { return set_running(true); }
    HRESULT STDMETHODCALLTYPE Stop() override { return set_running(false); }
    HRESULT STDMETHODCALLTYPE Reset() override { return S_OK; }

    HRESULT STDMETHODCALLTYPE SetEventHandle(HANDLE event) override
    {
        const std::scoped_lock lock(stream().mutex);
        stream().wanted = event;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE GetService(REFIID iid, void** service) override
    {
        return m_render.QueryInterface(iid, service);
    }

private:
    static HRESULT set_running(bool running)
    {
        const std::scoped_lock lock(stream().mutex);
        stream().running = running;
        return S_OK;
    }

    RenderClient m_render;
};

class Device final : public Shared<IMMDevice> {
public:
    HRESULT STDMETHODCALLTYPE Activate(REFIID iid, DWORD, PROPVARIANT*, void** object) override
    {
        return m_client.QueryInterface(iid, object);
    }
    HRESULT STDMETHODCALLTYPE OpenPropertyStore(DWORD, IPropertyStore**) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetId(LPWSTR*) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetState(DWORD* state) override
    {
        *state = DEVICE_STATE_ACTIVE;
        return S_OK;
    }

private:
    Client m_client;
};

class Enumerator final : public Shared<IMMDeviceEnumerator> {
public:
    HRESULT STDMETHODCALLTYPE EnumAudioEndpoints(EDataFlow, DWORD, IMMDeviceCollection**) override { return E_NOTIMPL; }
    HRESULT STDMETHODCALLTYPE GetDefaultAudioEndpoint(EDataFlow, ERole, IMMDevice** device) override
    {
        *device = &m_device;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE GetDevice(LPCWSTR, IMMDevice** device) override
    {
        *device = &m_device;
        return S_OK;
    }
    HRESULT STDMETHODCALLTYPE RegisterEndpointNotificationCallback(IMMNotificationClient*) override { return S_OK; }
    HRESULT STDMETHODCALLTYPE UnregisterEndpointNotificationCallback(IMMNotificationClient*) override { return S_OK; }

private:
    Device m_device;
};

bool ask_for_block(std::int64_t audible_qpc)
{
    const std::scoped_lock lock(stream().mutex);
    if (!stream().running || stream().wanted == nullptr) {
        return false;
    }
    stream().audible_qpc = audible_qpc;
    ResetEvent(stream().released);
    SetEvent(stream().wanted);
    return true;
}

std::int64_t block_qpc()
{
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    return std::llround(block_seconds() * static_cast<double>(frequency.QuadPart));
}

}

IMMDeviceEnumerator* create_enumerator(const Format& format)
{
    static Enumerator enumerator;
    const std::scoped_lock lock(stream().mutex);
    if (stream().released == nullptr) {
        stream().released = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    }
    stream().format = format;
    stream().staging.assign(static_cast<std::size_t>(format.channels * format.frames), 0);
    stream().ready = stream().staging;
    return &enumerator;
}

void render(float* interleaved, std::size_t frames, std::int64_t audible_qpc)
{
    if (!ask_for_block(audible_qpc)) {
        return;
    }
    const auto longest_wait_ms = static_cast<DWORD>(std::ceil(block_seconds() * units::milliseconds_per_second));
    if (WaitForSingleObject(stream().released, longest_wait_ms) != WAIT_OBJECT_0) {
        return;
    }
    const std::scoped_lock lock(stream().mutex);
    const std::size_t samples
        = std::min(frames * static_cast<std::size_t>(stream().format.channels), stream().ready.size());
    for (std::size_t i = 0; i < samples; ++i) {
        interleaved[i] = static_cast<float>(static_cast<double>(stream().ready[i]) / full_scale);
    }
}

std::optional<std::int64_t> mixed_end_qpc()
{
    const std::int64_t audible = stream().audible_qpc;
    if (audible == 0) {
        return std::nullopt;
    }
    return audible + blocks_ahead * block_qpc();
}

}
