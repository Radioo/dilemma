#include "features/demo_end.h"

#include <catch2/catch_test_macros.hpp>

using dilemma::demo_end::movie_length;
using dilemma::demo_end::never_reached;
using dilemma::demo_end::song_fade_tick;
using dilemma::demo_end::tick_seen;

TEST_CASE("a demo song fades out 90 frames before its end")
{
    constexpr int stock_end = 2400;
    constexpr int doubled_end = 2 * stock_end;
    CHECK(song_fade_tick(doubled_end - 90) == 2 * (stock_end - 90));
}

TEST_CASE("a demo check sees the tick before the last frame's, as the unmodified game does")
{
    CHECK(tick_seen(4620, 4618) == 4618);
    CHECK(tick_seen(0, 9000) == 0);
}

TEST_CASE("the tutorial movie is measured in its own frames")
{
    CHECK(movie_length(2 * 3500, true) == 3500);
    CHECK(movie_length(2 * 3500, false) == never_reached);
}
