#pragma once

#include "core/memory.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace dilemma {

template <std::size_t Capacity> class SavedBytes {
public:
    void save(std::uintptr_t address, std::size_t size = Capacity)
    {
        m_address = address;
        m_size = size;
        std::memcpy(m_bytes.data(), pointer_at(address), size);
    }

    void restore()
    {
        if (m_address != 0) {
            std::memcpy(pointer_at(m_address), m_bytes.data(), m_size);
            m_address = 0;
        }
    }

private:
    std::uintptr_t m_address = 0;
    std::size_t m_size = 0;
    std::array<std::uint8_t, Capacity> m_bytes{};
};

}
