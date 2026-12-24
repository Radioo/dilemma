#include "sub_screen/large_jacket.h"

#include <catch2/catch_test_macros.hpp>

#include <chrono>
#include <thread>

using namespace dilemma::sub_screen;

namespace {

bool arrives_soon(LargeJacket& jacket, AssetLibrary& assets)
{
    constexpr int most_tries = 500;
    constexpr std::chrono::milliseconds between_tries{10};
    for (int tries = 0; tries < most_tries; ++tries) {
        if (jacket.arrives(assets)) {
            return true;
        }
        std::this_thread::sleep_for(between_tries);
    }
    return false;
}

}

TEST_CASE("the small jacket is never blown up while the large one is being read")
{
    LargeJacket jacket;
    jacket.choose("no such folder/jacket.png");
    CHECK(jacket.shown_image("small") == blank_jacket_image);
}

TEST_CASE("a song whose large jacket cannot be read shows the small one and is not read again")
{
    AssetLibrary assets(SheetTint::none);
    LargeJacket jacket;
    jacket.choose("no such folder/jacket.png");
    REQUIRE(arrives_soon(jacket, assets));
    CHECK(jacket.shown_image("small") == "small");

    jacket.choose("no such folder/jacket.png");
    CHECK(jacket.shown_image("small") == "small");
}

TEST_CASE("a song without a large jacket shows the small one")
{
    LargeJacket jacket;
    jacket.choose("");
    CHECK(jacket.shown_image("small") == "small");
}
