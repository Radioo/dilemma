#include "core/cue_repeats.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>

namespace {

constexpr std::uintptr_t cue = 0xA6776;
constexpr std::uintptr_t other_cue = 0xA4F7C;
constexpr int clip = 7;
constexpr int other_clip = 8;

}

TEST_CASE("a cue frame shown for two updates is seen on the first update and repeated on the second")
{
    dilemma::CueRepeats repeats;
    CHECK_FALSE(repeats.repeated(cue, clip, 90, 100));
    CHECK(repeats.repeated(cue, clip, 90, 101));
}

TEST_CASE("a cue frame shown on an odd update is seen there")
{
    dilemma::CueRepeats repeats;
    CHECK_FALSE(repeats.repeated(cue, clip, 89, 100));
    CHECK_FALSE(repeats.repeated(cue, clip, 90, 101));
    CHECK(repeats.repeated(cue, clip, 90, 102));
}

TEST_CASE("a cue frame held for four updates is seen once for every two")
{
    dilemma::CueRepeats repeats;
    CHECK_FALSE(repeats.repeated(cue, clip, 0, 100));
    CHECK(repeats.repeated(cue, clip, 0, 101));
    CHECK_FALSE(repeats.repeated(cue, clip, 0, 102));
    CHECK(repeats.repeated(cue, clip, 0, 103));
}

TEST_CASE("a cue read twice in one update keeps the answer of that update")
{
    dilemma::CueRepeats repeats;
    CHECK_FALSE(repeats.repeated(cue, clip, 0, 100));
    CHECK_FALSE(repeats.repeated(cue, clip, 0, 100));
    CHECK(repeats.repeated(cue, clip, 0, 101));
    CHECK(repeats.repeated(cue, clip, 0, 101));
}

TEST_CASE("a cue frame shown again after a gap is seen again")
{
    dilemma::CueRepeats repeats;
    CHECK_FALSE(repeats.repeated(cue, clip, 90, 100));
    CHECK_FALSE(repeats.repeated(cue, clip, 90, 103));
}

TEST_CASE("every cue site and clip keeps its own history")
{
    dilemma::CueRepeats repeats;
    CHECK_FALSE(repeats.repeated(cue, clip, 90, 100));
    CHECK_FALSE(repeats.repeated(other_cue, clip, 90, 101));
    CHECK_FALSE(repeats.repeated(cue, other_clip, 90, 101));
    CHECK(repeats.repeated(cue, clip, 90, 101));
}
