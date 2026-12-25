#pragma once

#include "sub_screen/asset_library.h"
#include "sub_screen/song.h"

#include <cstddef>
#include <filesystem>

namespace dilemma::booth::song_catalog {

inline constexpr std::size_t chart_count = 3;
inline constexpr int highest_level = 15;

[[nodiscard]] dilemma::sub_screen::Songs read(
    const std::filesystem::path& database, const dilemma::sub_screen::AssetLibrary& assets);

}
