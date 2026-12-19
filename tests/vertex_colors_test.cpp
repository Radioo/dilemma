#include "core/vertex_colors.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma {

namespace {

constexpr std::size_t words_per_vertex = 7;
constexpr std::size_t color_word = 4;
using Quad = std::array<std::uint32_t, words_per_vertex * QuadColors::corners>;

Quad quad_with(const std::array<std::uint32_t, QuadColors::corners>& colors)
{
    Quad quad;
    quad.fill(0x11223344);
    for (std::size_t corner = 0; corner < colors.size(); ++corner) {
        quad.at((corner * words_per_vertex) + color_word) = colors.at(corner);
    }
    return quad;
}

}

TEST_CASE("a quad gets its colors back and keeps its new opacity")
{
    Quad quad = quad_with({0x10FFFFFF, 0x20FFEEDD, 0x30000000, 0x40010203});
    const QuadColors before = QuadColors::of(address_of(quad.data()));

    quad = quad_with({0x80FEFEFE, 0x80FEEDDC, 0x80000000, 0xFF000102});
    before.put_back_with_new_alpha(address_of(quad.data()));

    CHECK(quad == quad_with({0x80FFFFFF, 0x80FFEEDD, 0x80000000, 0xFF010203}));
}

}
