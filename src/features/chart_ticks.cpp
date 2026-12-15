#include "features/chart_ticks.h"

#include "features/machine_handover.h"
#include "features/tick_units.h"

#include <optional>

namespace dilemma::chart_ticks {

namespace {

safetyhook::MidHook g_read_hook;
safetyhook::MidHook g_skipped_ticks_hook;
std::optional<Layout> g_layout;
UpdateCount g_updates = nullptr;

void on_read(safetyhook::Context& ctx)
{
    ctx.edi = static_cast<std::uint32_t>(tick_units::whole_frame_ticks(static_cast<std::int32_t>(ctx.edi)));
}

void on_skipped_ticks_check(safetyhook::Context& ctx)
{
    if (!g_layout) {
        return;
    }
    if (!machine_handover::frame_start(g_updates())) {
        ctx.eip = game::address(g_layout->counted);
        return;
    }
    std::uintptr_t& advanced = ctx.*(g_layout->ticks_advanced);
    advanced = tick_units::stock_ticks_register(advanced);
}

}

bool matches(const Layout& layout)
{
    return game::matches(layout.read) && game::matches(layout.skipped_ticks_check);
}

bool install(const Layout& layout, UpdateCount updates)
{
    g_layout = layout;
    g_updates = updates;
    g_read_hook = game::mid_hook_at(layout.read, on_read);
    g_skipped_ticks_hook = game::mid_hook_at(layout.skipped_ticks_check, on_skipped_ticks_check);
    return g_read_hook && g_skipped_ticks_hook;
}

}
