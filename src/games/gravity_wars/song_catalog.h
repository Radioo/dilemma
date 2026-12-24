#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/song.h"

#include <filesystem>

namespace dilemma::gravity_wars::song_catalog {

[[nodiscard]] dilemma::sub_screen::Songs read(
    const std::filesystem::path& file, const dilemma::sub_screen::AssetLibrary& assets);

}
