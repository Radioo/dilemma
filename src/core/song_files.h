#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace dilemma::song_files {

inline constexpr const char* preview_folder = "/data/sound/preview";
inline constexpr const char* jacket_folder = "/data/graphics/jk";

[[nodiscard]] std::string jackets_for_preview(std::string_view preview);
[[nodiscard]] std::vector<std::string> looked_up_for_preview(std::string_view preview);

}
