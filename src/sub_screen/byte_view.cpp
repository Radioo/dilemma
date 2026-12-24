#include "sub_screen/byte_view.h"

#include "core/units.h"

#include <algorithm>
#include <bit>

namespace dilemma::sub_screen {

std::span<const std::uint8_t> ByteView::bytes(std::size_t at, std::size_t count) const
{
    if (at > m_bytes.size() || count > m_bytes.size() - at) {
        throw BadData("data ends early");
    }
    return m_bytes.subspan(at, count);
}

ByteView ByteView::from(std::size_t at) const
{
    if (at > m_bytes.size()) {
        throw BadData("data ends early");
    }
    return ByteView(m_bytes.subspan(at));
}

std::uint16_t ByteView::u16(std::size_t at) const
{
    const std::span<const std::uint8_t> value = bytes(at, sizeof(std::uint16_t));
    return static_cast<std::uint16_t>((value[0] << units::bits_per_byte) | value[1]);
}

std::uint32_t ByteView::u32(std::size_t at) const
{
    constexpr unsigned bits_per_word = 2 * units::bits_per_byte;
    return (static_cast<std::uint32_t>(u16(at)) << bits_per_word) | u16(at + sizeof(std::uint16_t));
}

float ByteView::f32(std::size_t at) const
{
    return std::bit_cast<float>(u32(at));
}

std::string ByteView::text(std::size_t at) const
{
    const ByteView rest = from(at);
    const auto end = std::ranges::find(rest.m_bytes, std::uint8_t{0});
    return {rest.m_bytes.begin(), end};
}

}
