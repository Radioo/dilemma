#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace dilemma::song_folder {

[[nodiscard]] std::vector<std::string> menu_files(std::string_view library, std::string_view folder);

}
