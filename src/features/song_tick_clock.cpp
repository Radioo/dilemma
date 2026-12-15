#include "features/song_tick_clock.h"

#include "features/machine_handover.h"
#include "features/tick_units.h"

#include <safetyhook.hpp>

#include <optional>

namespace dilemma::song_tick_clock {

namespace {

safetyhook::MidHook g_start_check_hook;
safetyhook::MidHook g_advance_hook;
safetyhook::MidHook g_start_time_hook;
std::optional<Layout> g_layout;
UpdateCount g_updates = nullptr;
std::int32_t g_previous_frame_tick = 0;

void on_advance(safetyhook::Context& ctx)
{
    if (!g_layout) {
        return;
    }
    const Layout& layout = *g_layout;
    const std::uintptr_t work = ctx.esi;
    const auto target = static_cast<std::int32_t>(ctx.eax);
    const std::int32_t tick = layout.tick.get(work);
    const bool frame_start = machine_handover::frame_start(g_updates());
    if (frame_start) {
        g_previous_frame_tick = tick_units::whole_frame_ticks(tick);
    }
    const song_tick::Progress next
        = song_tick::next_update(layout.rules, {.tick = tick, .behind = layout.behind.get(work)}, target, frame_start);
    layout.target.set(work, target);
    layout.tick.set(work, next.tick);
    layout.behind.set(work, next.behind);
    ctx.eip = game::address(layout.done);
}

void on_start_check(safetyhook::Context& ctx)
{
    if (g_layout && !machine_handover::frame_start(g_updates())) {
        ctx.eip = game::address(g_layout->start_checked);
    }
}

void on_start_time_taken(safetyhook::Context& ctx)
{
    if (g_layout && !machine_handover::frame_start(g_updates())) {
        ctx.eip = game::address(g_layout->done);
    }
}

}

std::int32_t previous_frame_tick()
{
    return g_previous_frame_tick;
}

bool matches(const Layout& layout)
{
    return game::matches(layout.start_check) && game::matches(layout.advance) && game::matches(layout.start_time_taken);
}

bool install(const Layout& layout, UpdateCount updates)
{
    g_layout = layout;
    g_updates = updates;
    g_start_check_hook = game::mid_hook_at(layout.start_check, on_start_check);
    g_advance_hook = game::mid_hook_at(layout.advance, on_advance);
    g_start_time_hook = game::mid_hook_at(layout.start_time_taken, on_start_time_taken);
    return g_start_check_hook && g_advance_hook && g_start_time_hook;
}

}
