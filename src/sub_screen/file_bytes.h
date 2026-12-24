#pragma once

#include <cstdint>
#include <filesystem>
#include <vector>

namespace dilemma::sub_screen {

[[nodiscard]] std::vector<std::uint8_t> read_file(const std::filesystem::path& file);

}
