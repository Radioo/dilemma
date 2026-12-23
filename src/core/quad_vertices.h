#pragma once

#include "core/memory.h"

#include <cstdint>

namespace dilemma {

class QuadVertices {
public:
    static constexpr std::uintptr_t count = 4;

    explicit QuadVertices(std::uintptr_t address) : m_address(address) {}

    [[nodiscard]] float y(std::uintptr_t vertex) const { return y_of.get(m_address + vertex * stride); }
    void set_y(std::uintptr_t vertex, float value) const { y_of.set(m_address + vertex * stride, value); }

private:
    static constexpr std::uintptr_t stride = 0xC;
    static constexpr Field<float> y_of{0x4};

    std::uintptr_t m_address;
};

}
