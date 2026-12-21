#include "core/ring_view.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cstddef>
#include <tuple>

namespace {

constexpr std::size_t shown_rows = 3;

}

TEST_CASE("the view stays where it is when it already shows the row")
{
    const auto [row, view] = GENERATE(table<std::size_t, std::size_t>({
        {4, 4},
        {5, 4},
        {6, 4},
        {0, 9},
        {1, 9},
    }));

    CHECK(dilemma::view_showing(row, view, 10, shown_rows) == view);
}

TEST_CASE("a row below the view becomes its last shown row")
{
    const auto [row, view, expected] = GENERATE(table<std::size_t, std::size_t, std::size_t>({
        {7, 4, 5},
        {8, 4, 6},
        {0, 7, 8},
    }));

    CHECK(dilemma::view_showing(row, view, 10, shown_rows) == expected);
}

TEST_CASE("a row above the view becomes its first shown row")
{
    const auto [row, view] = GENERATE(table<std::size_t, std::size_t>({
        {3, 4},
        {1, 4},
        {9, 0},
    }));

    CHECK(dilemma::view_showing(row, view, 10, shown_rows) == row);
}

TEST_CASE("the view scrolls the shorter way round the ring")
{
    CHECK(dilemma::view_showing(8, 0, 10, shown_rows) == 8);
    CHECK(dilemma::view_showing(5, 0, 10, shown_rows) == 3);
    CHECK(dilemma::view_showing(6, 0, 10, shown_rows) == 6);
}
