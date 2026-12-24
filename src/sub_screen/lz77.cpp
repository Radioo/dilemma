#include "sub_screen/lz77.h"

#include "core/units.h"
#include "sub_screen/byte_view.h"

namespace dilemma::sub_screen {

namespace {

constexpr unsigned distance_shift = 4;
constexpr unsigned length_mask = 0xF;
constexpr std::size_t shortest_match = 3;

void append_match(std::vector<std::uint8_t>& unpacked, unsigned token)
{
    const std::size_t distance = token >> distance_shift;
    if (distance == 0) {
        throw BadData("packed data ends early");
    }
    const std::size_t length = (token & length_mask) + shortest_match;
    for (std::size_t copied = 0; copied < length; ++copied) {
        unpacked.push_back(distance > unpacked.size() ? std::uint8_t{0} : unpacked[unpacked.size() - distance]);
    }
}

}

std::vector<std::uint8_t> unpack_lz77(std::span<const std::uint8_t> packed, std::size_t unpacked_size)
{
    const ByteView input(packed);
    std::vector<std::uint8_t> unpacked;
    unpacked.reserve(unpacked_size);
    std::size_t at = 0;
    unsigned literals = 0;
    unsigned literals_left = 0;
    while (unpacked.size() < unpacked_size) {
        if (literals_left == 0) {
            literals = input.u8(at++);
            literals_left = units::bits_per_byte;
        }
        if ((literals & 1U) != 0) {
            unpacked.push_back(input.u8(at++));
        } else {
            append_match(unpacked, input.u16(at));
            at += sizeof(std::uint16_t);
        }
        literals >>= 1U;
        --literals_left;
    }
    unpacked.resize(unpacked_size);
    return unpacked;
}

std::vector<std::uint8_t> unpack_block(std::span<const std::uint8_t> block)
{
    constexpr std::size_t packed_size_field = 4;
    constexpr std::size_t header_size = 8;
    const ByteView view(block);
    const std::size_t size = view.u32(0);
    const std::size_t packed_size = view.u32(packed_size_field);
    if (packed_size == 0) {
        const std::span<const std::uint8_t> raw = view.bytes(header_size, size);
        return {raw.begin(), raw.end()};
    }
    return unpack_lz77(view.bytes(header_size, packed_size), size);
}

}
