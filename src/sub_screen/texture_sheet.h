#pragma once

#include "sub_screen/ifs_package.h"

#include <cstddef>
#include <cstdint>
#include <flat_map>
#include <string>
#include <string_view>
#include <vector>

namespace dilemma::sub_screen {

enum class PixelFormat {
    bgra,
    bc1,
    bc3
};

struct RowLayout {
    std::size_t rows = 0;
    std::size_t bytes = 0;
};

enum class SheetTint {
    none,
    blue,
    magenta,
    pink,
    gold,
    white
};

struct PixelRect {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;

    [[nodiscard]] int width() const { return right - left; }
    [[nodiscard]] int height() const { return bottom - top; }

    bool operator==(const PixelRect&) const = default;
};

struct TextureSheet {
    int width = 0;
    int height = 0;
    PixelFormat format = PixelFormat::bgra;
    std::vector<std::uint8_t> pixels;
    SheetTint tint = SheetTint::none;
};

struct SheetImage {
    std::size_t sheet = 0;
    PixelRect area;
};

struct TextureSheets {
    std::vector<TextureSheet> sheets;
    std::flat_map<std::string, SheetImage, std::less<>> images;
};

[[nodiscard]] PixelFormat pixel_format_named(std::string_view name);
[[nodiscard]] RowLayout rows_of(PixelFormat format, int width, int height);
[[nodiscard]] TextureSheets read_texture_sheets(const IfsPackage& package);

}
