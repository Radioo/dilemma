#pragma once

#include <cstdint>
#include <optional>

namespace dilemma {

class CarriedRequest {
public:
    void carry(std::uint64_t update) noexcept;
    [[nodiscard]] bool take(std::uint64_t update) noexcept;

private:
    std::optional<std::uint64_t> m_due;
};

}
