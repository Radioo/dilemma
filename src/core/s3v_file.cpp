#include "core/s3v_file.h"

#include "core/memory.h"

namespace dilemma::s3v_file {

namespace {

constexpr std::size_t trailer_size = 0x20;
constexpr std::uint32_t magic = 0x30563353;
constexpr Field<std::uint32_t> trailer_magic{0x00};
constexpr Field<std::uint32_t> trailer_audio_size{0x08};

}

std::optional<std::uint32_t> audio_size(std::span<const std::byte> file)
{
    if (file.size() < trailer_size) {
        return std::nullopt;
    }
    const std::uintptr_t trailer = address_of(file.last(trailer_size).data());
    const std::uint32_t size = trailer_audio_size.get(trailer);
    if (trailer_magic.get(trailer) != magic || size > file.size() - trailer_size) {
        return std::nullopt;
    }
    return size;
}

}
