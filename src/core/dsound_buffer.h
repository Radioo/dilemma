#pragma once

#include "core/dsound_emu.h"
#include "core/song_clock.h"

#include <dmo.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <new>
#include <optional>
#include <vector>

namespace dilemma::dsound_emu {

inline constexpr DWORD bytes_per_frame = 4;
inline constexpr int channels = 2;
inline constexpr double sample_rate = 44100.0;
inline constexpr std::size_t remembered_blocks = 16;

[[nodiscard]] std::int64_t qpc_frequency();

template <typename Call> HRESULT out_of_memory_as_error(Call call)
{
    try {
        return call();
    } catch (const std::bad_alloc&) {
        return DSERR_OUTOFMEMORY;
    }
}

struct MixedBlock {
    DWORD start = 0;
    std::int64_t audible_qpc = 0;
    std::size_t frames = 0;
};

struct Pcm {
    std::vector<std::uint8_t> bytes;
};

class Buffer;

struct Mixer {
    std::recursive_mutex mutex;
    std::vector<Buffer*> buffers;
    DWORD block_bytes = 0;
    std::vector<std::int16_t> scratch;
    bool in_song_batch = false;
    SongClock song{qpc_frequency(), sample_rate};
    std::optional<SongSyncReport> finished_song;
};

extern Mixer g_mixer;

class ParamEqProxy;

struct BufferSetup {
    DWORD flags;
    WAVEFORMATEX format;
    bool primary;
    PlayCursor play_cursor;
};

class Buffer final : public IDirectSoundBuffer8, public IDirectSoundNotify {
public:
    Buffer(std::shared_ptr<Pcm> pcm, const BufferSetup& setup);
    Buffer(const Buffer&) = delete;
    Buffer& operator=(const Buffer&) = delete;
    Buffer(Buffer&&) = delete;
    Buffer& operator=(Buffer&&) = delete;
    ~Buffer();

    [[nodiscard]] Buffer* duplicate() const;
    [[nodiscard]] bool playing_with_song() const { return m_playing && m_follows_song; }
    void mix(float* out, std::size_t frames, std::optional<std::int64_t> song_frame, std::int64_t audible_qpc);

    STDMETHODIMP QueryInterface(REFIID iid, void** out) noexcept override;
    STDMETHODIMP_(ULONG) AddRef() noexcept override;
    STDMETHODIMP_(ULONG) Release() noexcept override;
    STDMETHODIMP GetCaps(LPDSBCAPS caps) noexcept override;
    STDMETHODIMP GetCurrentPosition(LPDWORD play, LPDWORD write) noexcept override;
    STDMETHODIMP GetFormat(LPWAVEFORMATEX format, DWORD size, LPDWORD written) noexcept override;
    STDMETHODIMP GetVolume(LPLONG volume) noexcept override;
    STDMETHODIMP GetPan(LPLONG pan) noexcept override;
    STDMETHODIMP GetFrequency(LPDWORD frequency) noexcept override;
    STDMETHODIMP GetStatus(LPDWORD status) noexcept override;
    STDMETHODIMP Initialize(LPDIRECTSOUND, LPCDSBUFFERDESC) noexcept override { return DSERR_ALREADYINITIALIZED; }
    STDMETHODIMP Lock(DWORD offset, DWORD bytes, LPVOID* first, LPDWORD first_bytes, LPVOID* second,
        LPDWORD second_bytes, DWORD flags) noexcept override;
    STDMETHODIMP Play(DWORD, DWORD, DWORD flags) noexcept override;
    STDMETHODIMP SetCurrentPosition(DWORD position) noexcept override;
    STDMETHODIMP SetFormat(LPCWAVEFORMATEX format) noexcept override;
    STDMETHODIMP SetVolume(LONG volume) noexcept override;
    STDMETHODIMP SetPan(LONG pan) noexcept override;
    STDMETHODIMP SetFrequency(DWORD) noexcept override { return DS_OK; }
    STDMETHODIMP Stop() noexcept override;
    STDMETHODIMP Unlock(LPVOID, DWORD, LPVOID, DWORD) noexcept override { return DS_OK; }
    STDMETHODIMP Restore() noexcept override { return DS_OK; }
    STDMETHODIMP SetFX(DWORD count, LPDSEFFECTDESC effects, LPDWORD results) noexcept override;
    STDMETHODIMP AcquireResources(DWORD, DWORD count, LPDWORD results) noexcept override;
    STDMETHODIMP GetObjectInPath(REFGUID object, DWORD, REFGUID iid, LPVOID* out) noexcept override;
    STDMETHODIMP SetNotificationPositions(DWORD count, LPCDSBPOSITIONNOTIFY positions) noexcept override;

private:
    void remember(const MixedBlock& block);
    [[nodiscard]] DWORD heard_position(std::int64_t now) const;
    [[nodiscard]] DWORD total_frames() const;
    HRESULT apply_effects(DWORD count, LPDSEFFECTDESC effects, LPDWORD results);
    bool copy_from_position(std::vector<std::int16_t>& scratch, std::size_t frames);
    bool copy_from_song(std::vector<std::int16_t>& scratch, std::size_t frames, std::int64_t song_frame);
    [[nodiscard]] DWORD write_cursor() const;
    void notify(DWORD start, DWORD advanced);
    void notify_stop();
    bool create_param_eq();
    void release_effect();
    void* interface_for(REFIID iid);

    LONG m_refs = 1;
    std::shared_ptr<Pcm> m_pcm;
    DWORD m_flags;
    WAVEFORMATEX m_format;
    bool m_primary;
    PlayCursor m_play_cursor;
    std::array<MixedBlock, remembered_blocks> m_mixed{};
    std::size_t m_mixed_count = 0;
    bool m_playing = false;
    bool m_looping = false;
    bool m_follows_song = false;
    DWORD m_position = 0;
    LONG m_volume = DSBVOLUME_MAX;
    float m_gain = 1.0f;
    LONG m_pan = DSBPAN_CENTER;
    std::vector<DSBPOSITIONNOTIFY> m_notifies;
    IMediaObjectInPlace* m_process = nullptr;
    ParamEqProxy* m_eq = nullptr;
};

}
