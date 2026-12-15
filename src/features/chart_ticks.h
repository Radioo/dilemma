#pragma once

#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::chart_ticks {

using UpdateCount = std::uint64_t (*)();

struct Layout {
    CodeSite read{};
    CodeSite skipped_ticks_check{};
    std::uintptr_t safetyhook::Context::* ticks_advanced{};
    std::uintptr_t counted{};
};

[[nodiscard]] bool matches(const Layout& layout);
[[nodiscard]] bool install(const Layout& layout, UpdateCount updates);

}
