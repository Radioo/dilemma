#pragma once

#include "sub_screen/texture_sheet.h"

#include <cstdint>
#include <span>

namespace dilemma::sub_screen {

[[nodiscard]] TextureSheets read_texture_package(std::span<const std::uint8_t> bytes);

}
