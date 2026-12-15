#pragma once

#include "core/memory.h"
#include "features/tick_units.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <cstdint>
#include <limits>

namespace dilemma::demo_end {

using UpdateCount = std::uint64_t (*)();

struct Layout {
    CodeSite clip_length_store;
    CodeSite end_check;
    std::uintptr_t end_unchecked;
    CodeSite song_fade_check;
    std::uintptr_t safetyhook::Context::* song_fade_limit;
    std::uintptr_t safetyhook::Context::* song_fade_work;
    Field<std::int32_t> previous_tick;
    CodeSite movie_fade_check;
    CodeSite movie_end_check;
};

inline constexpr std::int32_t fade_ticks = 90;
inline constexpr std::int32_t never_reached = std::numeric_limits<std::int32_t>::max();

[[nodiscard]] constexpr std::int32_t song_fade_tick(std::int32_t end_less_stock_fade)
{
    return end_less_stock_fade - fade_ticks;
}

[[nodiscard]] constexpr std::int32_t tick_seen(std::int32_t previous_tick, std::int32_t previous_frame_tick)
{
    return std::min(previous_tick, previous_frame_tick);
}

[[nodiscard]] constexpr std::int32_t movie_length(std::int32_t doubled_length, bool frame_start)
{
    return frame_start ? tick_units::stock_ticks(doubled_length) : never_reached;
}

[[nodiscard]] bool install(const Layout& layout, UpdateCount updates);

}
