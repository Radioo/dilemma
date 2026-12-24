#pragma once

#include "core/memory.h"

namespace dilemma::pin_box {

bool install(const CodeSite& open_box_update);
void count_update();
[[nodiscard]] bool is_open();
void erase_digit();

}
