#include "core/millisecond_text.h"

#include <catch2/catch_test_macros.hpp>

#include <string>

namespace {

std::string text_of(double early)
{
    std::string text;
    for (const char* sprite : dilemma::millisecond_text::of_early(early).shown()) {
        text += std::string(sprite).substr(5) + " ";
    }
    return text;
}

}

TEST_CASE("an early hit is written with a plus and a late hit with a minus")
{
    CHECK(text_of(16.666) == "plus 01 06 dot 07 m s ");
    CHECK(text_of(-150.0) == "minus 01 05 00 dot 00 m s ");
}

TEST_CASE("a hit exactly on time is written as minus zero like in SDVX 7")
{
    CHECK(text_of(0.0) == "minus 00 dot 00 m s ");
}
