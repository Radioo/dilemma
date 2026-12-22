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

TEST_CASE("an output as fast as the exclusive one needs no shift and a slower one holds the chart back")
{
    CHECK(song_position::output_shift_ms(7.5) == 0);
    CHECK(song_position::output_shift_ms(40.0) == -33);
    CHECK(song_position::output_shift_ms(2.5) == 5);
}

TEST_CASE("a position read before the next block is mixed does not move the start of the song")
{
    song_position::HeardStart start;

    CHECK(start.steady(500.0) == 500.0);
    CHECK(start.steady(510.0) == 500.0);
    CHECK(start.steady(500.0) == 500.0);
}

TEST_CASE("a later song start is taken over within three readings")
{
    song_position::HeardStart start;

    static_cast<void>(start.steady(500.0));
    static_cast<void>(start.steady(9000.0));
    static_cast<void>(start.steady(9000.0));

    CHECK(start.steady(9000.0) == 9000.0);
}
