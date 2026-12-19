#pragma once

#include "core/memory.h"

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma {

class QuadColors {
public:
    static constexpr std::size_t corners = 4;

    [[nodiscard]] static QuadColors of(std::uintptr_t vertices);
    void put_back_with_new_alpha(std::uintptr_t vertices) const;

private:
    std::array<std::uint32_t, corners> m_colors{};
};

}
