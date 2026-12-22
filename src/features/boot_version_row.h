#pragma once

#include "core/memory.h"

namespace dilemma::boot_version_row {

inline constexpr int default_row_height = 20;

struct Layout {
    CodeSite rows_start{};
    CodeSite print_colored{};
    int game_rows = 0;
    int row_height = default_row_height;
};

bool install(const Layout& layout);

}
