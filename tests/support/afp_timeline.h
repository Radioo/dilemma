#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <deque>
#include <vector>

namespace dilemma::afp_timeline_support {

inline constexpr std::uint32_t script_tag = 122;
inline constexpr std::uint32_t place_tag = 127;
inline constexpr std::uint32_t remove_tag = 128;
inline constexpr std::uint32_t camera_tag = 136;

class Record {
public:
    template <typename T> Record& add(T value)
    {
        const std::size_t at = m_bytes.size();
        m_bytes.resize(at + sizeof(T));
        std::memcpy(&m_bytes[at], &value, sizeof(T));
        return *this;
    }
    [[nodiscard]] const std::vector<std::uint8_t>& bytes() const { return m_bytes; }

private:
    std::vector<std::uint8_t> m_bytes;
};

class Timeline {
public:
    Timeline& frame();
    Timeline& tag(std::uint32_t type, const Record& record);
    [[nodiscard]] std::uintptr_t descriptor();

private:
    struct Descriptor {
        std::array<std::uint32_t, 2> before_pointers{};
        std::uintptr_t tags = 0;
        std::uintptr_t header = 0;
    };

    std::deque<std::vector<std::uint8_t>> m_records;
    std::vector<std::uintptr_t> m_tags;
    std::vector<std::uint32_t> m_frames;
    std::vector<std::uint32_t> m_header;
    Descriptor m_descriptor{};
};

}
