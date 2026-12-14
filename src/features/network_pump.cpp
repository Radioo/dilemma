#include "features/network_pump.h"

#include "hook/game_module.h"

#include "features/machine_handover.h"

#include <optional>

namespace dilemma::network_pump {

namespace {

std::optional<Layout> g_layout;
UpdateCount g_updates = nullptr;

void __cdecl pump_at_frame_starts()
{
    if (g_layout && machine_handover::frame_start(g_updates())) {
        g_layout->pump.get()();
    }
}

}

bool install(const Layout& layout, UpdateCount updates)
{
    if (!game::matches(layout.pump_call)) {
        return false;
    }
    g_layout = layout;
    g_updates = updates;
    return game::redirect_call(layout.pump_call, &pump_at_frame_starts);
}

}
