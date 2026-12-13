#pragma once

#include <array>
#include <cstddef>

namespace dilemma::afp_math {

inline constexpr std::size_t matrix_size = 6;
inline constexpr std::size_t color_channels = 4;

namespace matrix_index {
inline constexpr std::size_t a = 0;
inline constexpr std::size_t b = 1;
inline constexpr std::size_t c = 2;
inline constexpr std::size_t d = 3;
inline constexpr std::size_t tx = 4;
inline constexpr std::size_t ty = 5;
}

using Matrix = std::array<float, matrix_size>;
using Channels = std::array<float, color_channels>;

struct Color {
    Channels multiply;
    Channels add;

    friend bool operator==(const Color&, const Color&) = default;
};

inline constexpr Matrix identity{1.0F, 0.0F, 0.0F, 1.0F, 0.0F, 0.0F};
inline constexpr Color no_tint{{1.0F, 1.0F, 1.0F, 1.0F}, {0.0F, 0.0F, 0.0F, 0.0F}};

[[nodiscard]] Matrix multiply(const Matrix& outer, const Matrix& inner);
[[nodiscard]] Matrix translation(float x, float y);
[[nodiscard]] Color compose(const Color& outer, const Color& inner);

}
