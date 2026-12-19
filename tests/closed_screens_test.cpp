#include "features/closed_screens.h"

#include <catch2/catch_test_macros.hpp>

using dilemma::closed_screens::ClosedScreens;

TEST_CASE("the picture of a screen closed on a frame start stays for the rest of the frame")
{
    ClosedScreens screens;
    screens.drawn(0x40, 100);
    screens.closed(0x40, 100);
    CHECK_FALSE(screens.keeps_last_picture(100));
    CHECK(screens.keeps_last_picture(101));
    CHECK_FALSE(screens.keeps_last_picture(102));
}

TEST_CASE("a screen closed at the end of a frame is gone on the next frame start")
{
    ClosedScreens screens;
    screens.drawn(0x40, 101);
    screens.closed(0x40, 101);
    CHECK_FALSE(screens.keeps_last_picture(102));
}

TEST_CASE("closing a screen that is not in the last picture keeps nothing")
{
    ClosedScreens screens;
    screens.drawn(0x40, 98);
    screens.drawn(0x80, 100);
    screens.closed(0x40, 100);
    screens.closed(0xC0, 100);
    CHECK_FALSE(screens.keeps_last_picture(101));
}
