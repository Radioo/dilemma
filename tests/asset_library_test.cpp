#include "sub_screen/asset_library.h"

#include <catch2/catch_test_macros.hpp>

#include <cstdint>
#include <vector>

using namespace dilemma::sub_screen;

namespace {

TextureSheet sheet_of(int width, std::uint8_t shade)
{
    return {.width = width, .height = 1, .pixels = std::vector<std::uint8_t>(4, shade)};
}

}

TEST_CASE("a picture that is set again takes the place of the old one, so memory does not grow")
{
    AssetLibrary assets(SheetTint::none);
    assets.set_image("jacket", sheet_of(8, 1), {.right = 8, .bottom = 1});
    REQUIRE(assets.take_new_sheets().size() == 1);

    assets.set_image("jacket", sheet_of(16, 2), {.right = 16, .bottom = 1});
    CHECK(assets.take_new_sheets().empty());
    const std::vector<ChangedSheet> changed = assets.take_changed_sheets();
    REQUIRE(changed.size() == 1);
    CHECK(changed.front().place == 0);
    CHECK(changed.front().sheet.width == 16);
    CHECK(changed.front().sheet.pixels.front() == 2);
    CHECK(assets.take_changed_sheets().empty());
}

TEST_CASE("a picture set twice before it was drawn is handed over once, as the newest one")
{
    AssetLibrary assets(SheetTint::none);
    assets.set_image("jacket", sheet_of(8, 1), {.right = 8, .bottom = 1});
    assets.set_image("jacket", sheet_of(16, 2), {.right = 16, .bottom = 1});
    const std::vector<TextureSheet> sheets = assets.take_new_sheets();
    REQUIRE(sheets.size() == 1);
    CHECK(sheets.front().width == 16);
    CHECK(assets.take_changed_sheets().empty());
}
