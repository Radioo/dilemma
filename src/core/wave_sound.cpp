#include "core/wave_sound.h"

#include "core/memory.h"

#include <windows.h>

#include <mmsystem.h>

#include <mmreg.h>

#include <msacm.h>

#include <memory>
#include <type_traits>

namespace dilemma {

namespace {

constexpr FOURCC wave_form = mmioFOURCC('W', 'A', 'V', 'E');
constexpr FOURCC format_chunk = mmioFOURCC('f', 'm', 't', ' ');
constexpr FOURCC data_chunk = mmioFOURCC('d', 'a', 't', 'a');

static_assert(sizeof(WAVEFORMATEX) == wave_format_size);

struct CloseMemoryFile {
    void operator()(HMMIO file) const { mmioClose(file, 0); }
};
using MemoryFile = std::unique_ptr<std::remove_pointer_t<HMMIO>, CloseMemoryFile>;

struct CloseStream {
    void operator()(HACMSTREAM stream) const { acmStreamClose(stream, 0); }
};
using Stream = std::unique_ptr<std::remove_pointer_t<HACMSTREAM>, CloseStream>;

struct EncodedWave {
    WAVEFORMATEX* format = nullptr;
    std::span<std::byte> data;
};

MemoryFile open_in_memory(std::span<std::byte> bytes)
{
    MMIOINFO info{};
    info.fccIOProc = FOURCC_MEM;
    info.pchBuffer = reinterpret_cast<HPSTR>(bytes.data());
    info.cchBuffer = static_cast<LONG>(bytes.size());
    return MemoryFile{mmioOpenA(nullptr, &info, 0)};
}

std::span<std::byte> chunk_in(HMMIO file, MMCKINFO& riff, FOURCC id, std::span<std::byte> wave)
{
    MMCKINFO chunk{};
    chunk.ckid = id;
    if (mmioDescend(file, &chunk, &riff, MMIO_FINDCHUNK) != MMSYSERR_NOERROR) {
        return {};
    }
    mmioAscend(file, &chunk, 0);
    const std::size_t start = chunk.dwDataOffset;
    if (start > wave.size() || chunk.cksize > wave.size() - start) {
        return {};
    }
    return wave.subspan(start, chunk.cksize);
}

std::optional<EncodedWave> find_chunks(std::span<std::byte> wave)
{
    const MemoryFile file = open_in_memory(wave);
    MMCKINFO riff{};
    riff.fccType = wave_form;
    if (file == nullptr || mmioDescend(file.get(), &riff, nullptr, MMIO_FINDRIFF) != MMSYSERR_NOERROR) {
        return std::nullopt;
    }
    const std::span<std::byte> format = chunk_in(file.get(), riff, format_chunk, wave);
    const std::span<std::byte> data = chunk_in(file.get(), riff, data_chunk, wave);
    if (format.size() < sizeof(WAVEFORMATEX) || data.empty()) {
        return std::nullopt;
    }
    auto* const header = reinterpret_cast<WAVEFORMATEX*>(format.data());
    if (header->wFormatTag == WAVE_FORMAT_PCM || header->cbSize > format.size() - sizeof(WAVEFORMATEX)) {
        return std::nullopt;
    }
    return EncodedWave{.format = header, .data = data};
}

bool convert(HACMSTREAM stream, std::span<std::byte> encoded, std::vector<std::byte>& samples)
{
    ACMSTREAMHEADER header{};
    header.cbStruct = sizeof(header);
    header.pbSrc = reinterpret_cast<LPBYTE>(encoded.data());
    header.cbSrcLength = static_cast<DWORD>(encoded.size());
    header.pbDst = reinterpret_cast<LPBYTE>(samples.data());
    header.cbDstLength = static_cast<DWORD>(samples.size());
    if (acmStreamPrepareHeader(stream, &header, 0) != MMSYSERR_NOERROR) {
        return false;
    }
    const MMRESULT converted = acmStreamConvert(stream, &header, 0);
    acmStreamUnprepareHeader(stream, &header, 0);
    return converted == MMSYSERR_NOERROR && header.cbDstLengthUsed == samples.size();
}

}

std::optional<WaveSound> decode_wave(std::span<std::byte> wave)
{
    const std::optional<EncodedWave> encoded = find_chunks(wave);
    if (!encoded) {
        return std::nullopt;
    }
    WAVEFORMATEX decoded{};
    decoded.wFormatTag = WAVE_FORMAT_PCM;
    if (acmFormatSuggest(nullptr, encoded->format, &decoded, sizeof(decoded), ACM_FORMATSUGGESTF_WFORMATTAG)
        != MMSYSERR_NOERROR) {
        return std::nullopt;
    }
    HACMSTREAM opened = nullptr;
    if (acmStreamOpen(&opened, nullptr, encoded->format, &decoded, nullptr, 0, 0, ACM_STREAMOPENF_NONREALTIME)
        != MMSYSERR_NOERROR) {
        return std::nullopt;
    }
    const Stream stream{opened};
    DWORD size = 0;
    if (acmStreamSize(stream.get(), static_cast<DWORD>(encoded->data.size()), &size, ACM_STREAMSIZEF_SOURCE)
        != MMSYSERR_NOERROR) {
        return std::nullopt;
    }
    WaveSound sound{.samples = std::vector<std::byte>(size)};
    write(address_of(sound.format.data()), decoded);
    return convert(stream.get(), encoded->data, sound.samples) ? std::optional{std::move(sound)} : std::nullopt;
}

}
