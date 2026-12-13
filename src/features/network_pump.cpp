#include "features/network_pump.h"

#include "hook/game_module.h"

#include "features/machine_handover.h"

#include <optional>

namespace dilemma::network_pump {

namespace {

namespace request_queue {
constexpr Field<std::uint8_t> busy{0x00};
constexpr Field<std::uint8_t> sent{0x01};
}

struct NetworkState {
    std::int32_t connection;
    std::uint8_t busy;
    std::uint8_t sent;

    bool operator==(const NetworkState&) const = default;
};

std::optional<Layout> g_layout;
UpdateCount g_updates = nullptr;
std::uint64_t g_due = 0;

NetworkState current_state(const Layout& layout)
{
    const std::uintptr_t queue = layout.request_queue.get();
    return {layout.connection_state.get(), queue != 0 ? request_queue::busy.get(queue) : std::uint8_t{0},
        queue != 0 ? request_queue::sent.get(queue) : std::uint8_t{0}};
}

void __cdecl pump()
{
    if (!g_layout) {
        return;
    }
    const Layout& layout = *g_layout;
    if (layout.enabled.get() == 0 || g_updates() < g_due) {
        return;
    }
    const NetworkState before = current_state(layout);
    layout.connection_step.get()();
    layout.request_queue_step.get()();
    if (!(current_state(layout) == before)) {
        g_due = g_updates() + machine_handover::updates_after_handover;
    }
}

}

bool install(const Layout& layout, UpdateCount updates)
{
    if (!game::matches(layout.retry_wait.site) || !game::matches(layout.pump_call)) {
        return false;
    }
    g_layout = layout;
    g_updates = updates;
    if (!game::redirect_call(layout.pump_call, &pump)) {
        return false;
    }
    return game::patch_code(layout.retry_wait.site, layout.retry_wait.replacement);
}

}
