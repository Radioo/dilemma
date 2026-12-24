#pragma once

#include "core/memory.h"

#include <cstdint>
#include <optional>

namespace dilemma::pin_box {

bool install(const CodeSite& open_box_update);
std::optional<std::uint32_t> digits_after_erasing(std::uintptr_t open_box);
void count_update();
[[nodiscard]] bool is_open();
void erase_digit();

}
