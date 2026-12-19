#pragma once

#include "core/memory.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma {

template <std::size_t Size> class SavedBytes {
public:
    void save(std::uintptr_t address)
    {
        m_address = address;
        m_bytes = read<std::array<std::uint8_t, Size>>(address);
    }

    void restore()
    {
        if (m_address != 0) {
            write(m_address, m_bytes);
            m_address = 0;
        }
    }

private:
    std::uintptr_t m_address = 0;
    std::array<std::uint8_t, Size> m_bytes{};
};

}
