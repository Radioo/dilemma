#include "core/saved_ranges.h"

#include <catch2/catch_test_macros.hpp>

#include <array>

using dilemma::address_of;
using dilemma::SavedRanges;

TEST_CASE("every saved range gets its own bytes back")
{
    std::array<char, 4> first{'a', 'b', 'c', 'd'};
    std::array<char, 2> second{'e', 'f'};
    SavedRanges saved;
    saved.save(address_of(first.data()), 3);
    saved.save(address_of(first.data()), 0);
    saved.save(address_of(second.data()), 2);
    first = {'1', '2', '3', '4'};
    second = {'5', '6'};

    saved.restore();

    CHECK(first == std::array{'a', 'b', 'c', '4'});
    CHECK(second == std::array{'e', 'f'});
}

TEST_CASE("saved ranges are put back once")
{
    std::array<char, 2> bytes{'a', 'b'};
    SavedRanges saved;
    saved.save(address_of(bytes.data()), 2);
    saved.restore();
    bytes = {'y', 'z'};

    saved.restore();

    CHECK(bytes == std::array{'y', 'z'});
}
