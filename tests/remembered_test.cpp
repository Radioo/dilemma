#include "core/remembered.h"

#include <catch2/catch_test_macros.hpp>

#include <string>
#include <string_view>

namespace dilemma {

namespace {

TEST_CASE("only what was remembered is found", "[remembered]")
{
    Remembered<std::string, int> files;
    CHECK_FALSE(files.find("a").has_value());
    files.remember("a", 7);
    CHECK(files.find(std::string_view("a")) == 7);
    CHECK_FALSE(files.find("b").has_value());
}

TEST_CASE("the newest value is remembered", "[remembered]")
{
    Remembered<std::string, int> files;
    files.remember("a", 7);
    files.remember("a", 8);
    CHECK(files.find("a") == 8);
}

}

}
