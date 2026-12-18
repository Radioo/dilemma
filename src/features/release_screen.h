#pragma once

#include "core/memory.h"

#include <cstdint>

namespace dilemma::release_screen {

struct Layout {
    CodeSite texts_start;
    CodeSite leave;
    std::uintptr_t stay;
    CodeSite print_colored;
    std::uintptr_t start_pressed;
    std::uintptr_t text_engine;
};

bool install(const Layout& layout);

}
