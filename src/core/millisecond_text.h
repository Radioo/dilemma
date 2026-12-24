#pragma once

#include <array>
#include <cstddef>
#include <span>

namespace dilemma::millisecond_text {

inline constexpr std::size_t most_letters = 9;

struct Letters {
    std::array<const char*, most_letters> sprites{};
    std::size_t count = 0;

    [[nodiscard]] std::span<const char* const> shown() const { return std::span(sprites).first(count); }
};

[[nodiscard]] Letters of_early(double milliseconds);

}
