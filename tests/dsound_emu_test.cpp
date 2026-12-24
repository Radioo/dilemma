#include "core/dsound_emu.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace {

constexpr std::size_t buffer_frames = 64;
constexpr DWORD bytes_per_frame = 4;
constexpr std::int16_t half_scale = 16384;

IDirectSound8& device()
{
    static IDirectSound8* device = dilemma::dsound_emu::create_device();
    return *device;
}

WAVEFORMATEX stereo_pcm()
{
    return {WAVE_FORMAT_PCM, 2, 44100, 44100 * bytes_per_frame, static_cast<WORD>(bytes_per_frame), 16, 0};
}

HRESULT create_buffer(DWORD bytes, IDirectSoundBuffer** out)
{
    WAVEFORMATEX format = stereo_pcm();
    DSBUFFERDESC const desc{
        sizeof(DSBUFFERDESC), DSBCAPS_CTRLVOLUME | DSBCAPS_GETCURRENTPOSITION2, bytes, 0, &format, {}};
    return device().CreateSoundBuffer(&desc, out, nullptr);
}

IDirectSoundBuffer* buffer_of(std::int16_t left, std::int16_t right, std::size_t frames)
{
    IDirectSoundBuffer* buffer = nullptr;
    REQUIRE(create_buffer(static_cast<DWORD>(frames * bytes_per_frame), &buffer) == DS_OK);
    void* data = nullptr;
    DWORD bytes = 0;
    REQUIRE(buffer->Lock(0, 0, &data, &bytes, nullptr, nullptr, DSBLOCK_ENTIREBUFFER) == DS_OK);
    auto* samples = static_cast<std::int16_t*>(data);
    for (std::size_t frame = 0; frame < frames; ++frame) {
        samples[2 * frame] = left;
        samples[2 * frame + 1] = right;
    }
    buffer->Unlock(data, bytes, nullptr, 0);
    return buffer;
}

std::vector<float> mix(std::size_t frames)
{
    std::vector<float> out(frames * 2, 0.0f);
    dilemma::dsound_emu::render(out.data(), frames, 0);
    return out;
}

}

TEST_CASE("a playing buffer is mixed at its samples' level")
{
    IDirectSoundBuffer* buffer = buffer_of(half_scale, -half_scale, buffer_frames);
    buffer->Play(0, 0, DSBPLAY_LOOPING);

    const std::vector<float> out = mix(buffer_frames);

    CHECK(out[0] == 0.5f);
    CHECK(out[1] == -0.5f);
    CHECK(out[2 * buffer_frames - 2] == 0.5f);
    buffer->Release();
}

TEST_CASE("a stopped buffer is silent")
{
    IDirectSoundBuffer* buffer = buffer_of(half_scale, half_scale, buffer_frames);

    const std::vector<float> out = mix(buffer_frames);

    CHECK(out[0] == 0.0f);
    buffer->Release();
}

TEST_CASE("volume is in hundredths of a decibel")
{
    IDirectSoundBuffer* buffer = buffer_of(half_scale, half_scale, buffer_frames);
    buffer->SetVolume(-2000);
    buffer->Play(0, 0, DSBPLAY_LOOPING);

    CHECK(mix(buffer_frames)[0] == 0.05f);

    buffer->SetVolume(DSBVOLUME_MIN);
    CHECK(mix(buffer_frames)[0] == 0.0f);
    buffer->Release();
}

TEST_CASE("a one-shot buffer stops at its end, rewinds and signals the stop event")
{
    IDirectSoundBuffer* buffer = buffer_of(half_scale, half_scale, buffer_frames);
    IDirectSoundNotify* notify = nullptr;
    REQUIRE(buffer->QueryInterface(IID_IDirectSoundNotify, reinterpret_cast<void**>(&notify)) == S_OK);
    const HANDLE stopped = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    const DSBPOSITIONNOTIFY at_stop{DSBPN_OFFSETSTOP, stopped};
    notify->SetNotificationPositions(1, &at_stop);
    buffer->Play(0, 0, 0);

    const std::vector<float> out = mix(2 * buffer_frames);

    CHECK(out[2 * buffer_frames - 2] == 0.5f);
    CHECK(out[2 * buffer_frames] == 0.0f);
    DWORD status = 0;
    buffer->GetStatus(&status);
    CHECK(status == 0);
    DWORD play = 1;
    buffer->GetCurrentPosition(&play, nullptr);
    CHECK(play == 0);
    CHECK(WaitForSingleObject(stopped, 0) == WAIT_OBJECT_0);
    CloseHandle(stopped);
    notify->Release();
    buffer->Release();
}

TEST_CASE("a duplicate plays the original's samples")
{
    IDirectSoundBuffer* original = buffer_of(half_scale, half_scale, buffer_frames);
    IDirectSoundBuffer* duplicate = nullptr;
    REQUIRE(device().DuplicateSoundBuffer(original, &duplicate) == DS_OK);
    duplicate->Play(0, 0, DSBPLAY_LOOPING);

    CHECK(mix(buffer_frames)[0] == 0.5f);
    duplicate->Release();
    original->Release();
}

TEST_CASE("a buffer size DirectSound rejects is rejected the same way")
{
    auto* buffer = reinterpret_cast<IDirectSoundBuffer*>(1);
    CHECK(create_buffer(DSBSIZE_MAX + 1, &buffer) == DSERR_INVALIDPARAM);
    CHECK(buffer == nullptr);
    CHECK(create_buffer(0, &buffer) == DSERR_INVALIDPARAM);
}

namespace {

class MemoryLimit {
public:
    explicit MemoryLimit(std::size_t bytes) : m_job(CreateJobObjectW(nullptr, nullptr))
    {
        REQUIRE(AssignProcessToJobObject(m_job, GetCurrentProcess()) != FALSE);
        REQUIRE(set({.LimitFlags = JOB_OBJECT_LIMIT_PROCESS_MEMORY}, bytes));
    }
    MemoryLimit(const MemoryLimit&) = delete;
    MemoryLimit(MemoryLimit&&) = delete;
    MemoryLimit& operator=(const MemoryLimit&) = delete;
    MemoryLimit& operator=(MemoryLimit&&) = delete;
    ~MemoryLimit()
    {
        static_cast<void>(set({}, 0));
        CloseHandle(m_job);
    }

private:
    [[nodiscard]] bool set(const JOBOBJECT_BASIC_LIMIT_INFORMATION& limits, std::size_t bytes) const
    {
        JOBOBJECT_EXTENDED_LIMIT_INFORMATION extended{.BasicLimitInformation = limits, .ProcessMemoryLimit = bytes};
        return SetInformationJobObject(m_job, JobObjectExtendedLimitInformation, &extended, sizeof(extended)) != FALSE;
    }

    HANDLE m_job;
};

struct Exhausted {
    HRESULT result = DS_OK;
    bool failed_buffer_null = false;
    std::vector<IDirectSoundBuffer*> held;
};

Exhausted create_until_failure()
{
    Exhausted exhausted;
    while (exhausted.result == DS_OK) {
        IDirectSoundBuffer* buffer = nullptr;
        exhausted.result = create_buffer(DSBSIZE_MAX, &buffer);
        if (exhausted.result == DS_OK) {
            exhausted.held.push_back(buffer);
        }
        exhausted.failed_buffer_null = buffer == nullptr;
    }
    return exhausted;
}

}

TEST_CASE("running out of memory is reported as DSERR_OUTOFMEMORY, never thrown")
{
    const MemoryLimit limit(1ULL << 30);
    const Exhausted exhausted = create_until_failure();
    CHECK(exhausted.result == DSERR_OUTOFMEMORY);
    CHECK(exhausted.failed_buffer_null);
    for (IDirectSoundBuffer* buffer : exhausted.held) {
        buffer->Release();
    }
}

namespace {

std::int64_t qpc_frequency()
{
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    return frequency.QuadPart;
}

std::int64_t qpc_of_frames(std::int64_t frames)
{
    return frames * qpc_frequency() / 44100;
}

IDirectSoundBuffer* counting_buffer(std::size_t frames)
{
    IDirectSoundBuffer* buffer = nullptr;
    REQUIRE(create_buffer(static_cast<DWORD>(frames * bytes_per_frame), &buffer) == DS_OK);
    void* data = nullptr;
    DWORD bytes = 0;
    REQUIRE(buffer->Lock(0, 0, &data, &bytes, nullptr, nullptr, DSBLOCK_ENTIREBUFFER) == DS_OK);
    auto* samples = static_cast<std::int16_t*>(data);
    for (std::size_t frame = 0; frame < frames; ++frame) {
        samples[2 * frame] = static_cast<std::int16_t>(frame + 1);
        samples[2 * frame + 1] = 0;
    }
    buffer->Unlock(data, bytes, nullptr, 0);
    return buffer;
}

std::vector<float> mix_at(std::size_t frames, std::int64_t audible_qpc)
{
    std::vector<float> out(frames * 2, 0.0f);
    dilemma::dsound_emu::render(out.data(), frames, audible_qpc);
    return out;
}

float sample(std::int16_t value)
{
    return static_cast<float>(value) / 32768.0f;
}

}

TEST_CASE("a buffer started with the song plays the sample the song clock says is audible")
{
    IDirectSoundBuffer* stem = counting_buffer(1000);
    const std::int64_t song_start = 1'000'000'000;
    dilemma::dsound_emu::begin_song_batch(song_start, 0.0);
    stem->Play(0, 0, 0);
    dilemma::dsound_emu::end_song_batch();

    const std::vector<float> early = mix_at(200, song_start - qpc_of_frames(100));
    CHECK(early[2 * 99] == 0.0f);
    CHECK(early[2 * 100] == sample(1));
    CHECK(early[2 * 199] == sample(100));

    const std::vector<float> next = mix_at(200, song_start + qpc_of_frames(100));
    CHECK(next[0] == sample(101));

    stem->Stop();
    static_cast<void>(mix_at(200, song_start + qpc_of_frames(300)));
    const auto report = dilemma::dsound_emu::take_song_report();
    REQUIRE(report.has_value());
    CHECK(report.value_or(dilemma::SongSyncReport{}).first_frame == -100);
    CHECK(report.value_or(dilemma::SongSyncReport{}).blocks == 2);
    CHECK_FALSE(dilemma::dsound_emu::take_song_report().has_value());
    stem->Release();
}

TEST_CASE("a negative song lead given to the batch plays the song that much later")
{
    IDirectSoundBuffer* stem = counting_buffer(1000);
    const std::int64_t song_start = 3'000'000'000;
    dilemma::dsound_emu::begin_song_batch(song_start, -100.0 / 44100.0);
    stem->Play(0, 0, 0);
    dilemma::dsound_emu::end_song_batch();

    const std::vector<float> out = mix_at(200, song_start);
    CHECK(out[2 * 99] == 0.0f);
    CHECK(out[2 * 100] == sample(1));

    stem->Stop();
    static_cast<void>(mix_at(200, song_start + qpc_of_frames(300)));
    static_cast<void>(dilemma::dsound_emu::take_song_report());
    stem->Release();
}

TEST_CASE("every buffer started with the song reads the same song frame")
{
    IDirectSoundBuffer* first = counting_buffer(1000);
    IDirectSoundBuffer* second = counting_buffer(1000);
    const std::int64_t song_start = 2'000'000'000;
    dilemma::dsound_emu::begin_song_batch(song_start, 0.0);
    first->Play(0, 0, 0);
    second->Play(0, 0, 0);
    dilemma::dsound_emu::end_song_batch();

    const std::vector<float> out = mix_at(10, song_start + qpc_of_frames(50));

    CHECK(out[0] == 2.0f * sample(51));
    first->Release();
    second->Release();
    static_cast<void>(mix_at(10, song_start + qpc_of_frames(60)));
    static_cast<void>(dilemma::dsound_emu::take_song_report());
}

TEST_CASE("a buffer started outside the song keeps its own position")
{
    IDirectSoundBuffer* effect = counting_buffer(1000);
    effect->Play(0, 0, 0);

    const std::vector<float> out = mix_at(10, 123'456'789);

    CHECK(out[0] == sample(1));
    effect->Release();
}

namespace {

std::int64_t qpc_now()
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}

DWORD play_cursor(IDirectSoundBuffer* buffer)
{
    DWORD play = 0;
    REQUIRE(buffer->GetCurrentPosition(&play, nullptr) == DS_OK);
    return play;
}

}

TEST_CASE("a play cursor is the frame being heard now, not the frame mixed last")
{
    IDirectSoundBuffer* buffer = counting_buffer(1000);
    buffer->Play(0, 0, 0);
    constexpr std::int64_t heard_frames = 300;
    mix_at(buffer_frames * 8, qpc_now() - qpc_of_frames(heard_frames));
    const DWORD frame = play_cursor(buffer) / bytes_per_frame;
    CHECK(frame >= heard_frames);
    CHECK(frame < heard_frames + 64);
    buffer->Stop();
    buffer->Release();
}

TEST_CASE("a play cursor stays at the start until the first mixed block is heard")
{
    IDirectSoundBuffer* buffer = counting_buffer(1000);
    buffer->SetCurrentPosition(400);
    buffer->Play(0, 0, 0);
    mix_at(buffer_frames, qpc_now() + qpc_of_frames(44100));
    CHECK(play_cursor(buffer) == 400);
    buffer->Stop();
    buffer->Release();
}
