#pragma once

#include "hook/game_module.h"

#include <cstddef>
#include <cstdint>

namespace dilemma::freed_blocks {

struct Layout {
    CodeSite free;
    CodeSite block_size;
};

using Listener = void (*)(std::uintptr_t block, std::size_t size);

[[nodiscard]] bool matches(const Layout& layout);
bool install(const Layout& layout, Listener listener);

}
