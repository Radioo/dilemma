#pragma once

#include "hook/avs_files.h"
#include "hook/game_module.h"

#include <windows.h>

#include <cstdint>
#include <span>
#include <string_view>

namespace dilemma::letter_pictures {

struct Layout {
    avs::ThreadCreate thread_create{};
    CodeSite letter_drawn{};
    std::uintptr_t get_glyph_outline_import = 0;
    std::string_view menu_font;
    std::span<const LONG> heights;
};

[[nodiscard]] bool install(const Layout& layout);

}
