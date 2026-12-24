#include "core/two_dx_file.h"

#include "core/memory.h"

#include <cstdint>

namespace dilemma::two_dx_file {

namespace {

constexpr std::size_t file_header_size = 0x4C;
constexpr Field<std::int32_t> sound_count{0x14};
constexpr Field<std::uint32_t> first_sound{0x48};

constexpr std::size_t sound_header_size = 0x18;
constexpr Field<std::uint32_t> wave_start{0x04};
constexpr Field<std::uint32_t> wave_size{0x08};

}

std::optional<std::span<std::byte>> only_wave(std::span<std::byte> file)
{
    if (file.size() < file_header_size || sound_count.get(address_of(file.data())) != 1) {
        return std::nullopt;
    }
    const std::size_t start = first_sound.get(address_of(file.data()));
    if (start > file.size() - sound_header_size) {
        return std::nullopt;
    }
    const std::span<std::byte> sound = file.subspan(start);
    const std::size_t header = wave_start.get(address_of(sound.data()));
    const std::size_t size = wave_size.get(address_of(sound.data()));
    if (header > sound.size() || size > sound.size() - header) {
        return std::nullopt;
    }
    return sound.subspan(header, size);
}

}
