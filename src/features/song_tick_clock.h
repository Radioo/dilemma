#pragma once

#include "core/memory.h"
#include "core/song_tick.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::song_tick_clock {

using UpdateCount = std::uint64_t (*)();

struct Layout {
    CodeSite start_check;
    std::uintptr_t start_checked;
    CodeSite advance;
    CodeSite start_time_taken;
    std::uintptr_t done;
    Field<std::int32_t> tick;
    Field<std::int32_t> behind;
    Field<std::int32_t> target;
    song_tick::Rules rules;
};

[[nodiscard]] std::int32_t previous_frame_tick();
[[nodiscard]] bool matches(const Layout& layout);
[[nodiscard]] bool install(const Layout& layout, UpdateCount updates);

}
