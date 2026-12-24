#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/image_file.h"

#include <filesystem>

namespace dilemma::infinite_infection::sub_screen_art {

[[nodiscard]] dilemma::sub_screen::ImageFiles image_files(const std::filesystem::path& graphics);
void dress(dilemma::sub_screen::AssetLibrary& assets);

}
