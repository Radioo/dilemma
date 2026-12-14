#pragma once

#include <cstdint>
#include <span>

namespace dilemma::rtti {

[[nodiscard]] bool derives_from(std::uintptr_t object, std::span<const std::uintptr_t> type_descriptors);

}
