#pragma once

#include "core/release_feed.h"

#include <array>
#include <cstddef>
#include <span>
#include <string>
#include <vector>

namespace dilemma::release_page {

inline constexpr int left_x = 32;
inline constexpr int right_x = 688;

inline constexpr std::size_t ascii_characters = 128;
using CharacterWidths = std::array<int, ascii_characters>;

enum class Tone {
    white,
    cyan,
    yellow,
    green,
    grey
};

struct Text {
    int x = 0;
    int y = 0;
    Tone tone = Tone::white;
    std::string characters;

    bool operator==(const Text&) const = default;
};

struct Fit {
    CharacterWidths widths{};
    int glyphs = 0;
};

[[nodiscard]] int width_of(const std::string& text, const CharacterWidths& widths);
[[nodiscard]] Text right_aligned(Text text, const CharacterWidths& widths);
[[nodiscard]] std::string release_count(std::size_t releases);
[[nodiscard]] std::vector<Text> release_list(std::span<const Release> releases, const Fit& fit);

}
