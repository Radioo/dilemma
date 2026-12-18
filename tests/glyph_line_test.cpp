#include "core/glyph_line.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>

namespace {

using Catch::Approx;
using dilemma::CutRect;
using dilemma::glyph_line::Cell;

constexpr CutRect ink{.x = 2, .y = 4, .width = 20, .height = 40};
constexpr Cell cell{.width = 4.0F, .height = 10.0F};

std::array<float, 2> moved(const dilemma::afp_math::Matrix& matrix, float x, float y)
{
    using namespace dilemma::afp_math::matrix_index;
    return {matrix[a] * x + matrix[c] * y + matrix[tx], matrix[b] * x + matrix[d] * y + matrix[ty]};
}

}

TEST_CASE("an upright glyph fills its cell")
{
    const auto matrix = dilemma::glyph_line::upright(ink, cell, 30.0F);
    const auto top_left = moved(matrix, 2.0F, 4.0F);
    const auto bottom_right = moved(matrix, 22.0F, 44.0F);
    CHECK(top_left[0] == Approx(30.0F));
    CHECK(top_left[1] == Approx(0.0F).margin(0.001));
    CHECK(bottom_right[0] == Approx(34.0F));
    CHECK(bottom_right[1] == Approx(10.0F));
}

TEST_CASE("an upside down glyph covers the same place with its corners swapped")
{
    const auto matrix = dilemma::glyph_line::upside_down(ink, cell, 30.0F);
    const auto top_left = moved(matrix, 2.0F, 4.0F);
    const auto bottom_right = moved(matrix, 22.0F, 44.0F);
    CHECK(top_left[0] == Approx(34.0F));
    CHECK(top_left[1] == Approx(10.0F));
    CHECK(bottom_right[0] == Approx(30.0F));
    CHECK(bottom_right[1] == Approx(0.0F).margin(0.001));
}
