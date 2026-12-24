#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <stdexcept>
#include <string>

namespace dilemma::sub_screen {

class BadData : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

class ByteView {
public:
    explicit ByteView(std::span<const std::uint8_t> bytes) : m_bytes(bytes) {}

    [[nodiscard]] std::size_t size() const { return m_bytes.size(); }
    [[nodiscard]] std::span<const std::uint8_t> bytes(std::size_t at, std::size_t count) const;
    [[nodiscard]] ByteView part(std::size_t at, std::size_t count) const { return ByteView(bytes(at, count)); }
    [[nodiscard]] ByteView from(std::size_t at) const;
    [[nodiscard]] std::uint8_t u8(std::size_t at) const { return bytes(at, 1).front(); }
    [[nodiscard]] std::uint16_t u16(std::size_t at) const;
    [[nodiscard]] std::uint32_t u32(std::size_t at) const;
    [[nodiscard]] std::int16_t s16(std::size_t at) const { return static_cast<std::int16_t>(u16(at)); }
    [[nodiscard]] std::int32_t s32(std::size_t at) const { return static_cast<std::int32_t>(u32(at)); }
    [[nodiscard]] float f32(std::size_t at) const;
    [[nodiscard]] std::string text(std::size_t at) const;

private:
    std::span<const std::uint8_t> m_bytes;
};

}
