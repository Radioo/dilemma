#include "core/saved_bytes.h"

#include <catch2/catch_test_macros.hpp>

#include <array>

using dilemma::address_of;
using dilemma::SavedBytes;

TEST_CASE("restoring puts back only the bytes that were saved")
{
    std::array<char, 4> bytes{'a', 'b', 'c', 'd'};
    SavedBytes<4> saved;
    saved.save(address_of(bytes.data()), 2);
    bytes = {'w', 'x', 'y', 'z'};

    saved.restore();

    CHECK(bytes == std::array{'a', 'b', 'y', 'z'});
}

TEST_CASE("saved bytes are put back once")
{
    std::array<char, 2> bytes{'a', 'b'};
    SavedBytes<2> saved;
    saved.save(address_of(bytes.data()));
    saved.restore();
    bytes = {'y', 'z'};

    saved.restore();

    CHECK(bytes == std::array{'y', 'z'});
}
