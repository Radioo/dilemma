#pragma once

#include <array>

namespace dilemma::game_text {

using Color = std::array<float, 4>;
using PrintColored = int(__cdecl*)(int x, int y, const Color* color, const char* format, const char* text);

inline constexpr Color white{1.0F, 1.0F, 1.0F, 1.0F};
inline constexpr Color cyan{0.0F, 1.0F, 1.0F, 1.0F};

}
