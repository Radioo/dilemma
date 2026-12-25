#pragma once

#include <cstdint>
#include <span>

namespace dilemma {

[[nodiscard]] std::span<const std::uint8_t> own_file(const wchar_t* name);

}
