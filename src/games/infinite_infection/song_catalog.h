#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/song.h"

#include <cstddef>
#include <filesystem>

namespace dilemma::infinite_infection::song_catalog {

inline constexpr std::size_t chart_count = 4;
inline constexpr int highest_level = 16;

[[nodiscard]] dilemma::sub_screen::Songs read(
    const std::filesystem::path& file, const dilemma::sub_screen::AssetLibrary& assets);

}
