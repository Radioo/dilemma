#pragma once

#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::pin_digits {

struct Layout {
    CodeSite digit_entry;
    CodeSite digit_entry_done;
    CodeSite all_digits_typed;
    std::uintptr_t all_digits_typed_return;
};

using UpdateCount = std::uint64_t (*)();

bool install(const Layout& layout, UpdateCount updates);

}
