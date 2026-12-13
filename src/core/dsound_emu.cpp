#include "core/dsound_emu.h"

#include "core/dsound_buffer.h"
#include "core/song_clock.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <memory>
#include <mutex>
#include <optional>
#include <utility>

namespace dilemma::dsound_emu {

namespace {

constexpr DWORD primary_rate = 44100;
constexpr WORD primary_bits = 16;

WAVEFORMATEX buffer_format(const DSBUFFERDESC& desc, bool primary, Pcm& pcm)
{
    WAVEFORMATEX format{
        WAVE_FORMAT_PCM, channels, primary_rate, primary_rate * bytes_per_frame, bytes_per_frame, primary_bits, 0};
    if (primary) {
        return format;
    }
    pcm.bytes.assign(desc.dwBufferBytes, 0);
    if (desc.lpwfxFormat != nullptr) {
        format = *desc.lpwfxFormat;
    }
    return format;
}

Buffer* new_buffer(const DSBUFFERDESC& desc, bool primary, PlayCursor play_cursor)
{
    auto pcm = std::make_shared<Pcm>();
    const WAVEFORMATEX format = buffer_format(desc, primary, *pcm);
    return new Buffer(std::move(pcm), {desc.dwFlags, format, primary, play_cursor});
}

class Device final : public IDirectSound8 {
public:
    explicit Device(PlayCursor play_cursor) : m_play_cursor(play_cursor) {}

    STDMETHODIMP QueryInterface(REFIID iid, void** out) noexcept override
    {
        if (iid == IID_IUnknown || iid == IID_IDirectSound || iid == IID_IDirectSound8) {
            *out = this;
            AddRef();
            return S_OK;
        }
        *out = nullptr;
        return E_NOINTERFACE;
    }
    STDMETHODIMP_(ULONG) AddRef() noexcept override { return static_cast<ULONG>(InterlockedIncrement(&m_refs)); }
    STDMETHODIMP_(ULONG) Release() noexcept override
    {
        return static_cast<ULONG>(std::max<LONG>(InterlockedDecrement(&m_refs), 1));
    }
    STDMETHODIMP CreateSoundBuffer(LPCDSBUFFERDESC desc, LPDIRECTSOUNDBUFFER* out, LPUNKNOWN) noexcept override
    {
        *out = nullptr;
        const bool primary = (desc->dwFlags & DSBCAPS_PRIMARYBUFFER) != 0;
        if (!primary && (desc->dwBufferBytes < DSBSIZE_MIN || desc->dwBufferBytes > DSBSIZE_MAX)) {
            return DSERR_INVALIDPARAM;
        }
        return out_of_memory_as_error([&] {
            *out = new_buffer(*desc, primary, m_play_cursor);
            return DS_OK;
        });
    }
    STDMETHODIMP GetCaps(LPDSCAPS caps) noexcept override
    {
        const DWORD size = caps->dwSize;
        std::memset(caps, 0, size);
        caps->dwSize = size;
        caps->dwFlags = DSCAPS_PRIMARYSTEREO | DSCAPS_PRIMARY16BIT | DSCAPS_SECONDARYSTEREO | DSCAPS_SECONDARY16BIT;
        return DS_OK;
    }
    STDMETHODIMP DuplicateSoundBuffer(LPDIRECTSOUNDBUFFER original, LPDIRECTSOUNDBUFFER* out) noexcept override
    {
        *out = nullptr;
        return out_of_memory_as_error([&] {
            const auto* ours = dynamic_cast<Buffer*>(original);
            if (ours == nullptr) {
                return DSERR_INVALIDPARAM;
            }
            *out = ours->duplicate();
            return DS_OK;
        });
    }
    STDMETHODIMP SetCooperativeLevel(HWND, DWORD) noexcept override { return DS_OK; }
    STDMETHODIMP Compact() noexcept override { return DS_OK; }
    STDMETHODIMP GetSpeakerConfig(LPDWORD config) noexcept override
    {
        *config = DSSPEAKER_STEREO;
        return DS_OK;
    }
    STDMETHODIMP SetSpeakerConfig(DWORD) noexcept override { return DS_OK; }
    STDMETHODIMP Initialize(LPCGUID) noexcept override { return DSERR_ALREADYINITIALIZED; }
    STDMETHODIMP VerifyCertification(LPDWORD certified) noexcept override
    {
        *certified = DS_CERTIFIED;
        return DS_OK;
    }

private:
    LONG m_refs = 1;
    PlayCursor m_play_cursor;
};

std::optional<std::int64_t> song_frame_for_block(std::int64_t audible_qpc, std::size_t frames)
{
    SongClock& song = g_mixer.song;
    if (!song.armed()) {
        return std::nullopt;
    }
    if (std::ranges::any_of(g_mixer.buffers, [](const Buffer* buffer) { return buffer->playing_with_song(); })) {
        return song.block_start(audible_qpc, frames);
    }
    g_mixer.finished_song = song.report();
    song.disarm();
    return std::nullopt;
}

}

IDirectSound8* create_device(PlayCursor play_cursor)
{
    return new Device(play_cursor);
}

void render(float* interleaved, std::size_t frames, std::int64_t audible_qpc)
{
    const std::scoped_lock lock(g_mixer.mutex);
    g_mixer.block_bytes = static_cast<DWORD>(frames) * bytes_per_frame;
    const std::optional<std::int64_t> song_frame = song_frame_for_block(audible_qpc, frames);
    for (Buffer* buffer : g_mixer.buffers) {
        buffer->mix(interleaved, frames, song_frame, audible_qpc);
    }
}

void begin_song_batch(std::int64_t song_start_qpc, double song_lead_seconds)
{
    g_mixer.mutex.lock();
    g_mixer.in_song_batch = true;
    if (song_start_qpc != 0) {
        g_mixer.song.arm(song_start_qpc, song_lead_seconds);
    }
}

void end_song_batch()
{
    g_mixer.in_song_batch = false;
    g_mixer.mutex.unlock();
}

std::optional<SongSyncReport> take_song_report()
{
    const std::scoped_lock lock(g_mixer.mutex);
    return std::exchange(g_mixer.finished_song, std::nullopt);
}

}
