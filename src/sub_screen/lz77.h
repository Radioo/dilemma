#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace dilemma::sub_screen {

[[nodiscard]] std::vector<std::uint8_t> unpack_lz77(std::span<const std::uint8_t> packed, std::size_t unpacked_size);
[[nodiscard]] std::vector<std::uint8_t> unpack_block(std::span<const std::uint8_t> block);

}
