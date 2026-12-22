#pragma once

#include "core/memory.h"

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

namespace dilemma {

class SavedRanges {
public:
    void save(std::uintptr_t address, std::size_t size)
    {
        const std::size_t start = m_bytes.size();
        m_ranges.push_back({.address = address, .size = size});
        m_bytes.resize(start + size);
        if (size != 0) {
            std::memcpy(m_bytes.data() + start, pointer_at(address), size);
        }
    }

    void restore()
    {
        const std::uint8_t* saved = m_bytes.data();
        for (const Range& range : m_ranges) {
            if (range.size != 0) {
                std::memcpy(pointer_at(range.address), saved, range.size);
                saved += range.size;
            }
        }
        m_ranges.clear();
        m_bytes.clear();
    }

private:
    struct Range {
        std::uintptr_t address;
        std::size_t size;
    };

    std::vector<Range> m_ranges;
    std::vector<std::uint8_t> m_bytes;
};

}
