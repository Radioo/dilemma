#include "core/dsound_buffer.h"

#include <uuids.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <utility>

namespace dilemma::dsound_emu {

namespace {

constexpr LONG silent_mb = DSBVOLUME_MIN;
constexpr double mb_per_decade = 2000.0;
constexpr double decade = 10.0;
constexpr float sample_scale = 1.0f / 32768.0f;

std::int64_t qpc_now()
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}

}

std::int64_t qpc_frequency()
{
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    return frequency.QuadPart;
}

Mixer g_mixer;

class ParamEqProxy final : public IDirectSoundFXParamEq {
public:
    explicit ParamEqProxy(IDirectSoundFXParamEq* real) : m_real(real) {}

    STDMETHODIMP QueryInterface(REFIID iid, void** out) noexcept override
    {
        if (iid == IID_IUnknown || iid == IID_IDirectSoundFXParamEq) {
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
        const LONG left = InterlockedDecrement(&m_refs);
        if (left == 0) {
            m_real->Release();
            delete this;
        }
        return static_cast<ULONG>(left);
    }
    STDMETHODIMP SetAllParameters(LPCDSFXParamEq params) noexcept override
    {
        const std::scoped_lock lock(g_mixer.mutex);
        return m_real->SetAllParameters(params);
    }
    STDMETHODIMP GetAllParameters(LPDSFXParamEq params) noexcept override
    {
        const std::scoped_lock lock(g_mixer.mutex);
        return m_real->GetAllParameters(params);
    }

private:
    LONG m_refs = 1;
    IDirectSoundFXParamEq* m_real;
};

Buffer::Buffer(std::shared_ptr<Pcm> pcm, const BufferSetup& setup)
    : m_pcm(std::move(pcm)), m_flags(setup.flags), m_format(setup.format), m_primary(setup.primary),
      m_play_cursor(setup.play_cursor)
{
    if (!m_primary) {
        const std::scoped_lock lock(g_mixer.mutex);
        g_mixer.buffers.push_back(this);
    }
}

Buffer::~Buffer()
{
    const std::scoped_lock lock(g_mixer.mutex);
    std::erase(g_mixer.buffers, this);
    release_effect();
}

Buffer* Buffer::duplicate() const
{
    auto* copy = new Buffer(m_pcm, {m_flags, m_format, false, m_play_cursor});
    copy->m_volume = m_volume;
    copy->m_gain = m_gain;
    return copy;
}

void Buffer::mix(float* out, std::size_t frames, std::optional<std::int64_t> song_frame, std::int64_t audible_qpc)
{
    if (!m_playing || m_pcm->bytes.empty()) {
        return;
    }
    std::vector<std::int16_t>& scratch = g_mixer.scratch;
    scratch.assign(frames * channels, 0);
    const DWORD start = m_position;
    remember(MixedBlock{start, audible_qpc, frames});
    const bool ended = m_follows_song && song_frame && !m_looping ? copy_from_song(scratch, frames, *song_frame)
                                                                  : copy_from_position(scratch, frames);
    notify(start, static_cast<DWORD>(frames * bytes_per_frame));
    if (m_process != nullptr) {
        m_process->Process(static_cast<ULONG>(scratch.size()) * static_cast<ULONG>(sizeof(std::int16_t)),
            reinterpret_cast<BYTE*>(scratch.data()), 0, DMO_INPLACE_NORMAL);
    }
    for (std::size_t i = 0; i < scratch.size(); ++i) {
        out[i] += static_cast<float>(scratch[i]) * sample_scale * m_gain;
    }
    if (ended) {
        m_playing = false;
        notify_stop();
    }
}

void* Buffer::interface_for(REFIID iid)
{
    if (iid == IID_IUnknown || iid == IID_IDirectSoundBuffer || iid == IID_IDirectSoundBuffer8) {
        return static_cast<IDirectSoundBuffer8*>(this);
    }
    if (iid == IID_IDirectSoundNotify && !m_primary) {
        return static_cast<IDirectSoundNotify*>(this);
    }
    return nullptr;
}

STDMETHODIMP Buffer::QueryInterface(REFIID iid, void** out) noexcept
{
    *out = interface_for(iid);
    if (*out == nullptr) {
        return E_NOINTERFACE;
    }
    AddRef();
    return S_OK;
}

STDMETHODIMP_(ULONG) Buffer::AddRef() noexcept
{
    return static_cast<ULONG>(InterlockedIncrement(&m_refs));
}

STDMETHODIMP_(ULONG) Buffer::Release() noexcept
{
    const LONG left = InterlockedDecrement(&m_refs);
    if (left == 0) {
        delete this;
    }
    return static_cast<ULONG>(left);
}

STDMETHODIMP Buffer::GetCaps(LPDSBCAPS caps) noexcept
{
    caps->dwFlags = m_flags;
    caps->dwBufferBytes = static_cast<DWORD>(m_pcm->bytes.size());
    caps->dwUnlockTransferRate = 0;
    caps->dwPlayCpuOverhead = 0;
    return DS_OK;
}

STDMETHODIMP Buffer::GetCurrentPosition(LPDWORD play, LPDWORD write) noexcept
{
    const std::scoped_lock lock(g_mixer.mutex);
    if (play != nullptr) {
        *play = m_play_cursor == PlayCursor::heard && m_playing ? heard_position(qpc_now()) : m_position;
    }
    if (write != nullptr) {
        *write = write_cursor();
    }
    return DS_OK;
}

STDMETHODIMP Buffer::GetFormat(LPWAVEFORMATEX format, DWORD size, LPDWORD written) noexcept
{
    if (format != nullptr) {
        std::memcpy(format, &m_format, std::min<DWORD>(size, sizeof(m_format)));
    }
    if (written != nullptr) {
        *written = sizeof(m_format);
    }
    return DS_OK;
}

STDMETHODIMP Buffer::GetVolume(LPLONG volume) noexcept
{
    *volume = m_volume;
    return DS_OK;
}

STDMETHODIMP Buffer::GetPan(LPLONG pan) noexcept
{
    *pan = m_pan;
    return DS_OK;
}

STDMETHODIMP Buffer::GetFrequency(LPDWORD frequency) noexcept
{
    *frequency = m_format.nSamplesPerSec;
    return DS_OK;
}

STDMETHODIMP Buffer::GetStatus(LPDWORD status) noexcept
{
    const std::scoped_lock lock(g_mixer.mutex);
    *status = m_playing ? DSBSTATUS_PLAYING | (m_looping ? DSBSTATUS_LOOPING : 0) : 0;
    return DS_OK;
}

STDMETHODIMP Buffer::Lock(DWORD offset, DWORD bytes, LPVOID* first, LPDWORD first_bytes, LPVOID* second,
    LPDWORD second_bytes, DWORD flags) noexcept
{
    const auto size = static_cast<DWORD>(m_pcm->bytes.size());
    if (size == 0) {
        return DSERR_INVALIDCALL;
    }
    if ((flags & DSBLOCK_FROMWRITECURSOR) != 0) {
        const std::scoped_lock lock(g_mixer.mutex);
        offset = write_cursor();
    }
    if ((flags & DSBLOCK_ENTIREBUFFER) != 0) {
        bytes = size;
    }
    offset %= size;
    bytes = std::min(bytes, size);
    const DWORD head = std::min(bytes, size - offset);
    *first = m_pcm->bytes.data() + offset;
    *first_bytes = head;
    if (second != nullptr) {
        *second = bytes > head ? m_pcm->bytes.data() : nullptr;
    }
    if (second_bytes != nullptr) {
        *second_bytes = bytes - head;
    }
    return DS_OK;
}

STDMETHODIMP Buffer::Play(DWORD, DWORD, DWORD flags) noexcept
{
    const std::scoped_lock lock(g_mixer.mutex);
    if (!m_playing) {
        m_mixed_count = 0;
    }
    m_playing = true;
    m_looping = (flags & DSBPLAY_LOOPING) != 0;
    m_follows_song = g_mixer.in_song_batch;
    return DS_OK;
}

STDMETHODIMP Buffer::SetCurrentPosition(DWORD position) noexcept
{
    const std::scoped_lock lock(g_mixer.mutex);
    const auto size = static_cast<DWORD>(m_pcm->bytes.size());
    m_position = size == 0 ? 0 : (position % size) / bytes_per_frame * bytes_per_frame;
    m_mixed_count = 0;
    return DS_OK;
}

STDMETHODIMP Buffer::SetFormat(LPCWAVEFORMATEX format) noexcept
{
    m_format = *format;
    return DS_OK;
}

STDMETHODIMP Buffer::SetVolume(LONG volume) noexcept
{
    const std::scoped_lock lock(g_mixer.mutex);
    m_volume = std::clamp<LONG>(volume, silent_mb, DSBVOLUME_MAX);
    m_gain = m_volume <= silent_mb ? 0.0f : static_cast<float>(std::pow(decade, m_volume / mb_per_decade));
    return DS_OK;
}

STDMETHODIMP Buffer::SetPan(LONG pan) noexcept
{
    m_pan = pan;
    return DS_OK;
}

STDMETHODIMP Buffer::Stop() noexcept
{
    const std::scoped_lock lock(g_mixer.mutex);
    if (m_playing) {
        m_playing = false;
        notify_stop();
    }
    return DS_OK;
}

STDMETHODIMP Buffer::SetFX(DWORD count, LPDSEFFECTDESC effects, LPDWORD results) noexcept
{
    const std::scoped_lock lock(g_mixer.mutex);
    release_effect();
    return out_of_memory_as_error([&] { return apply_effects(count, effects, results); });
}

STDMETHODIMP Buffer::AcquireResources(DWORD, DWORD count, LPDWORD results) noexcept
{
    for (DWORD i = 0; i < count && results != nullptr; ++i) {
        results[i] = DSFXR_LOCSOFTWARE;
    }
    return DS_OK;
}

STDMETHODIMP Buffer::GetObjectInPath(REFGUID object, DWORD, REFGUID iid, LPVOID* out) noexcept
{
    const std::scoped_lock lock(g_mixer.mutex);
    if (m_eq == nullptr || (object != GUID_DSFX_STANDARD_PARAMEQ && object != GUID_All_Objects)) {
        *out = nullptr;
        return DSERR_OBJECTNOTFOUND;
    }
    return m_eq->QueryInterface(iid, out);
}

STDMETHODIMP Buffer::SetNotificationPositions(DWORD count, LPCDSBPOSITIONNOTIFY positions) noexcept
{
    const std::scoped_lock lock(g_mixer.mutex);
    return out_of_memory_as_error([&] {
        m_notifies.assign(positions, positions + count);
        return DS_OK;
    });
}

void Buffer::remember(const MixedBlock& block)
{
    m_mixed[m_mixed_count % remembered_blocks] = block;
    ++m_mixed_count;
}

DWORD Buffer::heard_position(std::int64_t now) const
{
    const auto size = static_cast<DWORD>(m_pcm->bytes.size());
    if (size == 0 || m_mixed_count == 0) {
        return m_position;
    }
    const std::size_t remembered = std::min(m_mixed_count, remembered_blocks);
    const std::int64_t frequency = qpc_frequency();
    for (std::size_t back = 1; back <= remembered; ++back) {
        const MixedBlock& block = m_mixed[(m_mixed_count - back) % remembered_blocks];
        if (block.audible_qpc > now) {
            continue;
        }
        const auto heard
            = static_cast<std::size_t>((now - block.audible_qpc) * static_cast<std::int64_t>(sample_rate) / frequency);
        const auto offset = static_cast<DWORD>(std::min(heard, block.frames)) * bytes_per_frame;
        return (block.start + offset) % size;
    }
    return m_mixed[(m_mixed_count - remembered) % remembered_blocks].start;
}

DWORD Buffer::total_frames() const
{
    return static_cast<DWORD>(m_pcm->bytes.size() / bytes_per_frame);
}

HRESULT Buffer::apply_effects(DWORD count, LPDSEFFECTDESC effects, LPDWORD results)
{
    for (DWORD i = 0; i < count; ++i) {
        const bool param_eq = effects[i].guidDSFXClass == GUID_DSFX_STANDARD_PARAMEQ && create_param_eq();
        if (results != nullptr) {
            results[i] = param_eq ? DSFXR_LOCSOFTWARE : DSFXR_UNKNOWN;
        }
        if (!param_eq) {
            return DSERR_FXUNAVAILABLE;
        }
    }
    return DS_OK;
}

bool Buffer::copy_from_position(std::vector<std::int16_t>& scratch, std::size_t frames)
{
    const DWORD total = total_frames();
    DWORD frame = m_position / bytes_per_frame;
    for (std::size_t i = 0; i < frames; ++i) {
        if (frame >= total && !m_looping) {
            m_position = 0;
            return true;
        }
        if (frame >= total) {
            frame = 0;
        }
        std::memcpy(&scratch[i * channels], &m_pcm->bytes[frame * bytes_per_frame], bytes_per_frame);
        ++frame;
    }
    m_position = frame * bytes_per_frame;
    return false;
}

bool Buffer::copy_from_song(std::vector<std::int16_t>& scratch, std::size_t frames, std::int64_t song_frame)
{
    const auto total = static_cast<std::int64_t>(total_frames());
    for (std::size_t i = 0; i < frames; ++i) {
        const std::int64_t frame = song_frame + static_cast<std::int64_t>(i);
        if (frame >= total) {
            m_position = 0;
            return true;
        }
        if (frame >= 0) {
            std::memcpy(&scratch[i * channels], &m_pcm->bytes[static_cast<std::size_t>(frame) * bytes_per_frame],
                bytes_per_frame);
        }
    }
    const std::int64_t next = std::max<std::int64_t>(0, song_frame + static_cast<std::int64_t>(frames));
    m_position = static_cast<DWORD>(next) * bytes_per_frame;
    return false;
}

DWORD Buffer::write_cursor() const
{
    const auto size = static_cast<DWORD>(m_pcm->bytes.size());
    return size == 0 ? 0 : (m_position + g_mixer.block_bytes) % size;
}

void Buffer::notify(DWORD start, DWORD advanced)
{
    const auto size = static_cast<DWORD>(m_pcm->bytes.size());
    for (const DSBPOSITIONNOTIFY& notify : m_notifies) {
        if (notify.dwOffset == DSBPN_OFFSETSTOP || notify.dwOffset >= size) {
            continue;
        }
        const DWORD ahead = (notify.dwOffset + size - start) % size;
        if (ahead < advanced) {
            SetEvent(notify.hEventNotify);
        }
    }
}

void Buffer::notify_stop()
{
    for (const DSBPOSITIONNOTIFY& notify : m_notifies) {
        if (notify.dwOffset == DSBPN_OFFSETSTOP) {
            SetEvent(notify.hEventNotify);
        }
    }
}

bool Buffer::create_param_eq()
{
    IMediaObject* dmo = nullptr;
    if (FAILED(CoCreateInstance(GUID_DSFX_STANDARD_PARAMEQ, nullptr, CLSCTX_INPROC_SERVER, IID_IMediaObject,
            reinterpret_cast<void**>(&dmo)))) {
        return false;
    }
    DMO_MEDIA_TYPE type{};
    type.majortype = MEDIATYPE_Audio;
    type.subtype = MEDIASUBTYPE_PCM;
    type.bFixedSizeSamples = TRUE;
    type.lSampleSize = bytes_per_frame;
    type.formattype = FORMAT_WaveFormatEx;
    type.cbFormat = sizeof(m_format);
    type.pbFormat = reinterpret_cast<BYTE*>(&m_format);
    IDirectSoundFXParamEq* eq = nullptr;
    const bool ok = SUCCEEDED(dmo->SetInputType(0, &type, 0)) && SUCCEEDED(dmo->SetOutputType(0, &type, 0))
        && SUCCEEDED(dmo->QueryInterface(IID_IMediaObjectInPlace, reinterpret_cast<void**>(&m_process)))
        && SUCCEEDED(dmo->QueryInterface(IID_IDirectSoundFXParamEq, reinterpret_cast<void**>(&eq)));
    dmo->Release();
    if (!ok) {
        if (eq != nullptr) {
            eq->Release();
        }
        release_effect();
        return false;
    }
    m_eq = new ParamEqProxy(eq);
    return true;
}

void Buffer::release_effect()
{
    if (m_process != nullptr) {
        m_process->Release();
        m_process = nullptr;
    }
    if (m_eq != nullptr) {
        m_eq->Release();
        m_eq = nullptr;
    }
}

}
