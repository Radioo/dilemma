#include "sub_screen/texture_sheet.h"

#include "sub_screen/byte_view.h"

#include <catch2/catch_test_macros.hpp>

using namespace dilemma::sub_screen;

TEST_CASE("a texture package names the pixel format of its sheets")
{
    CHECK(pixel_format_named("argb8888rev") == PixelFormat::bgra);
    CHECK(pixel_format_named("dxt1") == PixelFormat::bc1);
    CHECK(pixel_format_named("dxt5") == PixelFormat::bc3);
    CHECK_THROWS_AS(pixel_format_named("argb1555"), BadData);
}

TEST_CASE("a compressed sheet is stored in rows of four by four blocks")
{
    CHECK(rows_of(PixelFormat::bgra, 10, 6).rows == 6);
    CHECK(rows_of(PixelFormat::bgra, 10, 6).bytes == 40);
    CHECK(rows_of(PixelFormat::bc1, 10, 6).rows == 2);
    CHECK(rows_of(PixelFormat::bc1, 10, 6).bytes == 24);
    CHECK(rows_of(PixelFormat::bc3, 10, 6).rows == 2);
    CHECK(rows_of(PixelFormat::bc3, 10, 6).bytes == 48);
}
