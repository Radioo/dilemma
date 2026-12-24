#pragma once

#include <cstdint>
#include <map>
#include <span>
#include <utility>
#include <vector>

namespace dilemma::sub_screen {

struct LetterPicture {
    int width = 0;
    int height = 0;
    std::vector<std::uint8_t> coverage;
};

struct SizedLetter {
    int size = 0;
    wchar_t letter = 0;

    auto operator<=>(const SizedLetter&) const = default;
};

using LetterAtlas = std::map<SizedLetter, LetterPicture>;

[[nodiscard]] LetterPicture with_even_margins(const LetterPicture& letter, int margin);
[[nodiscard]] LetterAtlas read_letter_atlas(std::span<const std::uint8_t> library);

}
