#pragma once

#include "sub_screen/movie_clip.h"

#include <compare>
#include <cstddef>
#include <string>
#include <vector>

namespace dilemma::sub_screen {

enum class Face {
    numbers,
    words
};

inline constexpr std::size_t face_count = 2;

struct TextStyle {
    Face face = Face::numbers;
    int size = 0;
    int outline = 0;

    auto operator<=>(const TextStyle&) const = default;
};

struct Glyph {
    Picture picture;
    float start = 0.0F;
    float advance = 0.0F;
};

using Text = std::vector<Glyph>;

class TextSource {
public:
    TextSource() = default;
    TextSource(const TextSource&) = delete;
    TextSource(TextSource&&) = delete;
    TextSource& operator=(const TextSource&) = delete;
    TextSource& operator=(TextSource&&) = delete;
    virtual ~TextSource() = default;

    [[nodiscard]] virtual Text text(const TextStyle& style, const std::wstring& words) = 0;
};

enum class Align {
    left,
    center,
    right
};

struct TextPlace {
    Point at;
    Align align = Align::center;
    afp_math::Channels color{1.0F, 1.0F, 1.0F, 1.0F};
};

[[nodiscard]] float width_of(const Text& text);
[[nodiscard]] Pictures written(const Text& text, const Point& center, float most_width);
void draw_text(DrawList& list, const Text& text, const TextPlace& place);

}
