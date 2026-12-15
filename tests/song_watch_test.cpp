#include "core/song_watch.h"

#include <catch2/catch_test_macros.hpp>

namespace {

constexpr int song_scene = 20;
constexpr int result_scene = 17;

}

TEST_CASE("a song runs from the flag rising to the scene change")
{
    dilemma::SongWatch watch;

    CHECK_FALSE(watch.in_song(false, song_scene));
    CHECK(watch.in_song(true, song_scene));
    CHECK(watch.in_song(true, song_scene));
    CHECK_FALSE(watch.in_song(true, result_scene));
}

TEST_CASE("the flag left over from the last song does not start the next one")
{
    dilemma::SongWatch watch;

    CHECK(watch.in_song(true, song_scene));
    CHECK_FALSE(watch.in_song(true, result_scene));
    CHECK_FALSE(watch.in_song(true, song_scene));
    CHECK_FALSE(watch.in_song(false, song_scene));
    CHECK(watch.in_song(true, song_scene));
}

TEST_CASE("a flag cleared in the song scene ends the song")
{
    dilemma::SongWatch watch;

    CHECK(watch.in_song(true, song_scene));
    CHECK_FALSE(watch.in_song(false, song_scene));
}
