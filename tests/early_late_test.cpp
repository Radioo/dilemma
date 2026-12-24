#include "core/early_late.h"

#include <catch2/catch_test_macros.hpp>
#include <catch2/generators/catch_generators.hpp>

#include <cstdint>

namespace early_late = dilemma::early_late;

TEST_CASE("The game draws EARLY or LATE only for the judgements the player wants it for")
{
    struct Case {
        std::int32_t offset;
        early_late::WantedWords wanted;
        std::int32_t expected;
    };
    const Case each = GENERATE(values<Case>({
        {.offset = -5, .wanted = {.nears = true}, .expected = -5},
        {.offset = 3, .wanted = {.nears = true}, .expected = 3},
        {.offset = 2, .wanted = {.nears = true}, .expected = 0},
        {.offset = -1, .wanted = {.nears = true}, .expected = 0},
        {.offset = 2, .wanted = {.nears = true, .criticals = true}, .expected = 3},
        {.offset = -1, .wanted = {.nears = true, .criticals = true}, .expected = -3},
        {.offset = 0, .wanted = {.nears = true, .criticals = true}, .expected = 0},
        {.offset = 8, .wanted = {}, .expected = 0},
        {.offset = -2, .wanted = {}, .expected = 0},
    }));
    CHECK(early_late::offset_with_word(each.offset, each.wanted) == each.expected);
}

TEST_CASE("Ticks before the note read as positive milliseconds")
{
    CHECK(early_late::early_milliseconds(-1) == 17);
    CHECK(early_late::early_milliseconds(2) == -33);
    CHECK(early_late::early_milliseconds(-8) == 133);
    CHECK(early_late::early_milliseconds(0) == 0);
}

TEST_CASE("The place list and the game's own option hold the same places in two orders")
{
    CHECK(early_late::other_order_of_places(0) == 0);
    CHECK(early_late::other_order_of_places(1) == 2);
    CHECK(early_late::other_order_of_places(2) == 1);
    CHECK(early_late::other_order_of_places(3) == 4);
    CHECK(early_late::other_order_of_places(4) == 3);
}
