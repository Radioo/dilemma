#pragma once

#include "features/song_previews.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::preview_player {

struct Layout {
    CodeSite asked{};
    CodeSite due{};
    std::uintptr_t nothing_due = 0;
    void (*also_when_asked)() = nullptr;
};

[[nodiscard]] bool install(const Layout& layout, const song_previews::Layout& previews);

}
