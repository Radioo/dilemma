#include "core/song_position.h"

#include <catch2/catch_test_macros.hpp>

namespace song_position = dilemma::song_position;

TEST_CASE("a played position moves by the shift")
{
    CHECK(song_position::heard_ms(1000, 25) == 1025);
    CHECK(song_position::heard_ms(1000, -25) == 975);
}

TEST_CASE("a position before the song starts is left alone")
{
    CHECK(song_position::heard_ms(0, 25) == 0);
    CHECK(song_position::heard_ms(-1, 25) == -1);
}

TEST_CASE("a negative shift never takes a playing song before its start")
{
    CHECK(song_position::heard_ms(10, -40) == 0);
}
