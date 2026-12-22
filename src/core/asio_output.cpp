#include "core/asio_output.h"
#include "core/units.h"

#include "core/device_clock.h"

#include <windows.h>

#include <avrt.h>
#include <objbase.h>

#include "asiosys.h"

#include "asio.h"
#include "asiodrivers.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <format>
#include <optional>
#include <vector>

extern AsioDrivers* asioDrivers;
bool loadAsioDriver(char* name);

namespace dilemma::asio_output {

namespace {

constexpr long max_drivers = 32;
constexpr std::size_t name_length = 32;
constexpr DWORD switch_timeout_ms = 1000;
constexpr DWORD direct_wait_ms = 10;
constexpr long asio_engine_version2 = 2;
constexpr output_pairs::PairGains full_gains{1.0f, 1.0f, 1.0f, 1.0f};

struct State {
    Render render;
    long frames = 0;
    int outputs = 0;
    int channels = output_pairs::stereo_outputs;
    std::array<ASIOBufferInfo, output_pairs::all_outputs> buffers{};
    std::array<ASIOSampleType, output_pairs::all_outputs> types{};
    std::array<std::atomic<float>, output_pairs::pair_count> gains{};
    bool output_ready = false;
    HANDLE switched = nullptr;
    HANDLE done = nullptr;
    std::atomic<long> index{0};
    std::optional<DeviceClock> device_clock;
    std::atomic<std::int64_t> block_qpc{0};
    std::int64_t latency_qpc = 0;
    std::vector<float> mix;
};

State g_state;

struct OpenJob {
    Request request;
    std::vector<std::string> log;
    bool ok = false;
};

template <typename T> void store(void* buffer, long frame, T value)
{
    static_cast<T*>(buffer)[frame] = value;
}

constexpr int pcm16_bits = 16;
constexpr int pcm18_bits = 18;
constexpr int pcm20_bits = 20;
constexpr int pcm24_bits = 24;
constexpr int pcm32_bits = 32;

constexpr double full_scale(int bits)
{
    return static_cast<double>((std::int64_t{1} << (bits - 1)) - 1);
}

std::int32_t scaled(float sample, double full_scale)
{
    return static_cast<std::int32_t>(std::lround(static_cast<double>(sample) * full_scale));
}

void convert(float sample, ASIOSampleType type, void* buffer, long frame)
{
    const float s = std::clamp(sample, -1.0f, 1.0f);
    switch (type) {
    case ASIOSTInt16LSB:
        store<std::int16_t>(buffer, frame, static_cast<std::int16_t>(scaled(s, full_scale(pcm16_bits))));
        break;
    case ASIOSTInt24LSB: {
        const std::int32_t v = scaled(s, full_scale(pcm24_bits));
        auto* bytes = static_cast<std::uint8_t*>(buffer) + 3 * frame;
        bytes[0] = static_cast<std::uint8_t>(v);
        bytes[1] = static_cast<std::uint8_t>(v >> units::bits_per_byte);
        bytes[2] = static_cast<std::uint8_t>(v >> (2 * units::bits_per_byte));
        break;
    }
    case ASIOSTInt32LSB:
        store<std::int32_t>(buffer, frame, scaled(s, full_scale(pcm32_bits)));
        break;
    case ASIOSTFloat32LSB:
        store<float>(buffer, frame, s);
        break;
    case ASIOSTFloat64LSB:
        store<double>(buffer, frame, s);
        break;
    case ASIOSTInt32LSB16:
        store<std::int32_t>(buffer, frame, scaled(s, full_scale(pcm16_bits)));
        break;
    case ASIOSTInt32LSB18:
        store<std::int32_t>(buffer, frame, scaled(s, full_scale(pcm18_bits)));
        break;
    case ASIOSTInt32LSB20:
        store<std::int32_t>(buffer, frame, scaled(s, full_scale(pcm20_bits)));
        break;
    case ASIOSTInt32LSB24:
        store<std::int32_t>(buffer, frame, scaled(s, full_scale(pcm24_bits)));
        break;
    default:
        break;
    }
}

bool supported(ASIOSampleType type)
{
    switch (type) {
    case ASIOSTInt16LSB:
    case ASIOSTInt24LSB:
    case ASIOSTInt32LSB:
    case ASIOSTFloat32LSB:
    case ASIOSTFloat64LSB:
    case ASIOSTInt32LSB16:
    case ASIOSTInt32LSB18:
    case ASIOSTInt32LSB20:
    case ASIOSTInt32LSB24:
        return true;
    default:
        return false;
    }
}

std::int64_t qpc_now()
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}

output_pairs::PairGains current_gains()
{
    output_pairs::PairGains gains{};
    std::ranges::transform(g_state.gains, gains.begin(), [](const std::atomic<float>& gain) { return gain.load(); });
    return gains;
}

void render_block(long index)
{
    std::ranges::fill(g_state.mix, 0.0f);
    g_state.render(
        g_state.mix.data(), static_cast<std::size_t>(g_state.frames), g_state.block_qpc.load() + g_state.latency_qpc);
    const output_pairs::PairGains gains = current_gains();
    const output_pairs::Mix mix{.samples = g_state.mix, .channels = g_state.channels};
    for (int output = 0; output < g_state.outputs; ++output) {
        void* out = g_state.buffers[output].buffers[index];
        for (long frame = 0; frame < g_state.frames; ++frame) {
            convert(output_pairs::sample(mix, static_cast<std::size_t>(frame), output, gains), g_state.types[output],
                out, frame);
        }
    }
    if (g_state.output_ready) {
        ASIOOutputReady();
    }
}

DWORD WINAPI render_thread(LPVOID)
{
    DWORD task = 0;
    if (HANDLE mm = AvSetMmThreadCharacteristicsW(L"Pro Audio", &task)) {
        AvSetMmThreadPriority(mm, AVRT_PRIORITY_CRITICAL);
    }
    for (;;) {
        if (WaitForSingleObject(g_state.switched, switch_timeout_ms) != WAIT_OBJECT_0) {
            continue;
        }
        render_block(g_state.index.load());
        SetEvent(g_state.done);
    }
}

ASIOTime* on_switch_time_info(ASIOTime* time, long index, ASIOBool direct)
{
    g_state.block_qpc = g_state.device_clock
        ? g_state.device_clock->block_started(qpc_now(), static_cast<std::size_t>(g_state.frames))
        : qpc_now();
    g_state.index = index;
    ResetEvent(g_state.done);
    SetEvent(g_state.switched);
    if (direct != ASIOFalse) {
        WaitForSingleObject(g_state.done, direct_wait_ms);
    }
    return time;
}

void on_switch(long index, ASIOBool direct)
{
    on_switch_time_info(nullptr, index, direct);
}

void on_rate_changed(ASIOSampleRate)
{
}

long on_message(long selector, long value, void*, double*)
{
    switch (selector) {
    case kAsioSelectorSupported:
        return value == kAsioEngineVersion || value == kAsioSupportsTimeInfo ? 1 : 0;
    case kAsioEngineVersion:
        return asio_engine_version2;
    case kAsioSupportsTimeInfo:
        return 1;
    default:
        return 0;
    }
}

ASIOCallbacks g_callbacks{on_switch, on_rate_changed, on_message, on_switch_time_info};

std::string choose_driver(const std::string& wanted, std::vector<std::string>& log)
{
    if (asioDrivers == nullptr) {
        asioDrivers = new AsioDrivers();
    }
    std::array<std::array<char, name_length>, max_drivers> storage{};
    std::array<char*, max_drivers> names{};
    for (long i = 0; i < max_drivers; ++i) {
        names[i] = storage[i].data();
    }
    const long count = asioDrivers->getDriverNames(names.data(), max_drivers);
    for (long i = 0; i < count; ++i) {
        log.push_back(std::format("asio driver {}: {}", i, names[i]));
    }
    for (long i = 0; i < count; ++i) {
        if (wanted == names[i]) {
            return names[i];
        }
    }
    return count > 0 ? names[0] : std::string();
}

struct BufferSizes {
    long minimum = 0;
    long maximum = 0;
    long preferred = 0;
};

bool load_driver(OpenJob& job, std::string& name)
{
    name = choose_driver(job.request.driver_name, job.log);
    if (name.empty()) {
        job.log.emplace_back("asio: no driver registered");
        return false;
    }
    job.log.push_back("asio: opening " + name);
    if (!loadAsioDriver(name.data())) {
        job.log.emplace_back("asio: the driver could not be loaded");
        return false;
    }
    ASIODriverInfo info{};
    info.asioVersion = asio_engine_version2;
    if (ASIOInit(&info) != ASE_OK) {
        job.log.push_back(std::string("asio: init failed: ") + info.errorMessage);
        return false;
    }
    return true;
}

std::optional<BufferSizes> configure_format(OpenJob& job)
{
    long inputs = 0;
    long outputs = 0;
    long granularity = 0;
    BufferSizes sizes;
    if (ASIOGetChannels(&inputs, &outputs) != ASE_OK
        || ASIOGetBufferSize(&sizes.minimum, &sizes.maximum, &sizes.preferred, &granularity) != ASE_OK) {
        job.log.emplace_back("asio: the driver does not report its outputs and buffer sizes");
        return std::nullopt;
    }
    g_state.outputs = output_pairs::outputs_to_open(job.request.outputs, outputs);
    job.log.push_back(std::format(
        "asio: {} outputs asked for, driver has {}, opening {}", job.request.outputs, outputs, g_state.outputs));
    if (g_state.outputs == 0) {
        return std::nullopt;
    }
    if (g_state.outputs == output_pairs::all_outputs) {
        g_state.channels = job.request.separate_channels;
    }
    if (ASIOCanSampleRate(sample_rate) != ASE_OK || ASIOSetSampleRate(sample_rate) != ASE_OK) {
        job.log.emplace_back("asio: the driver refuses 44100 Hz");
        return std::nullopt;
    }
    return sizes;
}

bool read_channel_types(OpenJob& job)
{
    for (int channel = 0; channel < g_state.outputs; ++channel) {
        ASIOChannelInfo channel_info{};
        channel_info.channel = channel;
        channel_info.isInput = ASIOFalse;
        if (ASIOGetChannelInfo(&channel_info) != ASE_OK || !supported(channel_info.type)) {
            job.log.push_back(
                std::format("asio: output {} has unsupported sample type {}", channel, channel_info.type));
            return false;
        }
        g_state.types[channel] = channel_info.type;
    }
    return true;
}

bool create_buffers(OpenJob& job, long preferred)
{
    g_state.output_ready = ASIOOutputReady() == ASE_OK;
    g_state.frames = preferred;
    for (int channel = 0; channel < g_state.outputs; ++channel) {
        g_state.buffers[channel].isInput = ASIOFalse;
        g_state.buffers[channel].channelNum = channel;
    }
    if (ASIOCreateBuffers(g_state.buffers.data(), g_state.outputs, preferred, &g_callbacks) != ASE_OK) {
        job.log.emplace_back("asio: createBuffers failed");
        return false;
    }
    return read_channel_types(job);
}

long start_render_thread(long preferred)
{
    long input_latency = 0;
    long output_latency = 0;
    ASIOGetLatencies(&input_latency, &output_latency);
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    g_state.latency_qpc = std::llround(output_latency * static_cast<double>(frequency.QuadPart) / sample_rate);
    g_state.device_clock.emplace(frequency.QuadPart, sample_rate);
    g_state.mix.assign(static_cast<std::size_t>(preferred * g_state.channels), 0.0f);
    g_state.switched = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    g_state.done = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (HANDLE thread = CreateThread(nullptr, 0, render_thread, nullptr, 0, nullptr)) {
        CloseHandle(thread);
    }
    return output_latency;
}

double frames_in_ms(long frames)
{
    return static_cast<double>(frames) * units::milliseconds_per_second / sample_rate;
}

void log_opened(OpenJob& job, const std::string& name, const BufferSizes& sizes, long output_latency)
{
    job.log.push_back(std::format("asio: {}, buffer {} frames (min {}, max {}, preferred), {:.2f} ms, output latency "
                                  "{} frames ({:.2f} ms), sample type {}, outputReady {}",
        name, sizes.preferred, sizes.minimum, sizes.maximum, frames_in_ms(sizes.preferred), output_latency,
        frames_in_ms(output_latency), g_state.types[0], g_state.output_ready ? "yes" : "no"));
}

bool open_driver(OpenJob& job)
{
    std::string name;
    if (!load_driver(job, name)) {
        return false;
    }
    const std::optional<BufferSizes> sizes = configure_format(job);
    if (!sizes || !create_buffers(job, sizes->preferred)) {
        return false;
    }
    if (g_state.outputs == output_pairs::stereo_outputs || g_state.channels > output_pairs::stereo_outputs) {
        set_gains(full_gains);
    }
    const long output_latency = start_render_thread(sizes->preferred);
    if (ASIOStart() != ASE_OK) {
        job.log.emplace_back("asio: start failed");
        return false;
    }
    log_opened(job, name, *sizes, output_latency);
    return true;
}

DWORD WINAPI open_thread(LPVOID parameter)
{
    auto* job = static_cast<OpenJob*>(parameter);
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    job->ok = open_driver(*job);
    if (SUCCEEDED(com) && !job->ok) {
        CoUninitialize();
    }
    return 0;
}

}

void set_gains(const output_pairs::PairGains& gains)
{
    for (std::size_t pair = 0; pair < gains.size(); ++pair) {
        g_state.gains[pair] = gains[pair];
    }
}

Opened open(const Request& request, Render render, const Log& log)
{
    g_state.render = std::move(render);
    OpenJob job;
    job.request = request;
    if (HANDLE thread = CreateThread(nullptr, 0, open_thread, &job, 0, nullptr)) {
        WaitForSingleObject(thread, INFINITE);
        CloseHandle(thread);
    }
    for (const std::string& line : job.log) {
        log(line);
    }
    if (!job.ok) {
        return {};
    }
    return {.outputs = g_state.outputs, .channels = g_state.channels, .frames = g_state.frames};
}

}
