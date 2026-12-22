#include "games/gravity_wars/edition_hooks.h"

#include "hook/game_module.h"

#include <algorithm>
#include <cstddef>

namespace dilemma::gravity_wars::edition_hooks {

namespace {

bool in_this_edition(const EditionHook& hook)
{
    return hook.site->rva != not_in_this_edition.rva;
}

}

bool match(std::span<const EditionHook> hooks)
{
    return std::ranges::all_of(
        hooks, [](const EditionHook& hook) { return !in_this_edition(hook) || game::matches(*hook.site); });
}

bool install(std::span<const EditionHook> hooks, std::span<safetyhook::MidHook> installed)
{
    if (!match(hooks)) {
        return false;
    }
    bool all_installed = true;
    for (std::size_t i = 0; i < hooks.size(); ++i) {
        if (in_this_edition(hooks[i])) {
            installed[i] = game::mid_hook_at(*hooks[i].site, hooks[i].callback);
            all_installed = all_installed && static_cast<bool>(installed[i]);
        }
    }
    return all_installed;
}

}
