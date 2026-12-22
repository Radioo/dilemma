#pragma once

#include "core/memory.h"
#include "core/release_page.h"

#include <cstdint>

namespace dilemma::release_screen {

inline constexpr int default_footer_y = 1180;

struct Layout {
    CodeSite texts_start{};
    CodeSite leave{};
    std::uintptr_t stay = 0;
    CodeSite print_colored{};
    std::uintptr_t start_pressed = 0;
    std::uintptr_t text_engine = 0;
    release_page::Area area{};
    int footer_y = default_footer_y;
};

bool install(const Layout& layout);

}
