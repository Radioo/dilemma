#pragma once

#include "sub_screen/asset_library.h"

#include <filesystem>
#include <string>
#include <vector>

namespace dilemma::sub_screen {

struct ImageFile {
    std::string prefix;
    std::filesystem::path file;
    SheetTint tint = SheetTint::none;
};

using ImageFiles = std::vector<ImageFile>;

[[nodiscard]] TextureSheets read_png_file(const std::filesystem::path& file);
[[nodiscard]] TextureSheets read_image_file(const std::filesystem::path& file);
void add_image_file(AssetLibrary& assets, const ImageFile& images);

}
