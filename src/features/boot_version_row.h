#pragma once

#include "core/memory.h"

namespace dilemma::boot_version_row {

struct Layout {
    CodeSite rows_start;
    CodeSite print_colored;
};

bool install(const Layout& layout);

}
