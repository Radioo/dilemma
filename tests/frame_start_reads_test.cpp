#include "features/frame_start_reads.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>

using dilemma::FrameStartReads;

namespace {

constexpr std::uintptr_t title_screen = 0x100;
constexpr std::uintptr_t attract_screen = 0x200;

}

TEST_CASE("a status that changes during a frame is seen at the next frame start")
{
    FrameStartReads<int> reads;
    int credits = 0;
    const auto read = [&credits] { return credits; };

    CHECK(reads.at(title_screen, 10, read) == 0);
    credits = 1;
    CHECK(reads.at(title_screen, 11, read) == 0);
    CHECK(reads.at(title_screen, 12, read) == 1);
}

TEST_CASE("each caller keeps the status it saw at the frame start")
{
    FrameStartReads<int> reads;
    int credits = 0;
    const auto read = [&credits] { return credits++; };

    reads.at(title_screen, 10, read);
    reads.at(attract_screen, 10, read);

    CHECK(reads.at(title_screen, 11, read) == 0);
    CHECK(reads.at(attract_screen, 11, read) == 1);
}

TEST_CASE("a caller that did not read at the frame start reads the current status")
{
    FrameStartReads<int> reads;
    int credits = 0;
    const auto read = [&credits] { return credits; };

    CHECK(reads.at(title_screen, 10, read) == 0);
    credits = 1;
    CHECK(reads.at(title_screen, 13, read) == 1);
    credits = 2;
    CHECK(reads.at(title_screen, 14, read) == 2);
}
