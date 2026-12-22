#pragma once

#include "core/memory.h"
#include "games/gravity_wars/edition.h"

#include <safetyhook.hpp>

#include <span>

namespace dilemma::gravity_wars {

struct EditionHook {
    PerEdition<CodeSite> site;
    safetyhook::MidHookFn callback;
};

inline constexpr CodeSite not_in_this_edition{};

namespace edition_hooks {

[[nodiscard]] bool match(std::span<const EditionHook> hooks);
[[nodiscard]] bool install(std::span<const EditionHook> hooks, std::span<safetyhook::MidHook> installed);

}

}
