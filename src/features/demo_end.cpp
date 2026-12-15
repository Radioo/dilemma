#include "features/demo_end.h"

#include "features/machine_handover.h"
#include "features/song_tick_clock.h"

#include <algorithm>
#include <array>
#include <optional>

namespace dilemma::demo_end {

namespace {

std::optional<Layout> g_layout;
UpdateCount g_updates = nullptr;

bool at_frame_start()
{
    return machine_handover::frame_start(g_updates());
}

void on_clip_length_store(safetyhook::Context& ctx)
{
    ctx.ecx = tick_units::doubled_register(ctx.ecx);
}

void on_end_check(safetyhook::Context& ctx)
{
    if (!g_layout) {
        return;
    }
    if (!at_frame_start()) {
        ctx.eip = game::address(g_layout->end_unchecked);
        return;
    }
    ctx.edx = static_cast<std::uint32_t>(
        tick_seen(static_cast<std::int32_t>(ctx.edx), song_tick_clock::previous_frame_tick()));
}

void on_song_fade_check(safetyhook::Context& ctx)
{
    if (!g_layout) {
        return;
    }
    std::uintptr_t& limit = ctx.*(g_layout->song_fade_limit);
    const std::int32_t previous = g_layout->previous_tick.get(ctx.*(g_layout->song_fade_work));
    const bool reached = at_frame_start()
        && tick_seen(previous, song_tick_clock::previous_frame_tick())
            >= song_fade_tick(static_cast<std::int32_t>(limit));
    limit = static_cast<std::uint32_t>(reached ? previous : never_reached);
}

void on_movie_fade_check(safetyhook::Context& ctx)
{
    ctx.ecx = static_cast<std::uint32_t>(movie_length(static_cast<std::int32_t>(ctx.ecx), at_frame_start()));
}

void on_movie_end_check(safetyhook::Context& ctx)
{
    if (!at_frame_start()) {
        ctx.edx = static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::min());
    }
}

struct Check {
    CodeSite Layout::* site;
    safetyhook::MidHookFn callback;
};

constexpr std::array checks{
    Check{&Layout::clip_length_store, on_clip_length_store},
    Check{&Layout::end_check, on_end_check},
    Check{&Layout::song_fade_check, on_song_fade_check},
    Check{&Layout::movie_fade_check, on_movie_fade_check},
    Check{&Layout::movie_end_check, on_movie_end_check},
};

std::array<safetyhook::MidHook, checks.size()> g_hooks;

}

bool install(const Layout& layout, UpdateCount updates)
{
    if (!std::ranges::all_of(checks, [&layout](const Check& check) { return game::matches(layout.*check.site); })) {
        return false;
    }
    g_layout = layout;
    g_updates = updates;
    for (std::size_t i = 0; i < checks.size(); ++i) {
        g_hooks[i] = game::mid_hook_at(layout.*checks[i].site, checks[i].callback);
    }
    return std::ranges::all_of(g_hooks, [](const safetyhook::MidHook& hook) { return static_cast<bool>(hook); });
}

}
