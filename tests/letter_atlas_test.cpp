#include "sub_screen/letter_atlas.h"

#include "sub_screen/byte_view.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <vector>

using namespace dilemma::sub_screen;

TEST_CASE("each letter picture is found by its size and letter")
{
    const LetterAtlas atlas = read_letter_atlas(std::vector<std::uint8_t>{
        0, 36, 0x9F, 0x77, 0, 3, 0, 2, 0, 0, 100, 0xFF, 7, 0, 0, 22, 0x9F, 0x76, 0, 1, 0, 1, 9});
    REQUIRE(atlas.size() == 2);
    const LetterPicture& accented = atlas.at({.size = 36, .letter = L'\u9F77'});
    CHECK(accented.width == 3);
    CHECK(accented.height == 2);
    CHECK(accented.coverage == std::vector<std::uint8_t>{0, 0, 100, 0xFF, 7, 0});
    CHECK(atlas.at({.size = 22, .letter = L'\u9F76'}).coverage == std::vector<std::uint8_t>{9});
}

TEST_CASE("a letter file that ends inside a picture is refused")
{
    CHECK_THROWS_AS(read_letter_atlas(std::vector<std::uint8_t>{0, 36, 0x9F, 0x77, 0, 3, 0, 2, 0}), BadData);
}
