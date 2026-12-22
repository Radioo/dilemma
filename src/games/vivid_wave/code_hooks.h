#pragma once

#include "core/memory.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>

namespace dilemma::vivid_wave {

struct CodeHook {
    CodeSite site;
    safetyhook::MidHookFn callback;
};

template <std::size_t N> [[nodiscard]] bool match(const std::array<CodeHook, N>& hooks)
{
    return std::ranges::all_of(hooks, [](const CodeHook& hook) { return game::matches(hook.site); });
}

template <std::size_t N>
[[nodiscard]] bool install_all(const std::array<CodeHook, N>& hooks, std::array<safetyhook::MidHook, N>& installed)
{
    if (!match(hooks)) {
        return false;
    }
    std::ranges::transform(
        hooks, installed.begin(), [](const CodeHook& hook) { return game::mid_hook_at(hook.site, hook.callback); });
    return std::ranges::all_of(installed, [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); });
}

}
