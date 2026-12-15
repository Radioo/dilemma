#include "games/infinite_infection/lane_wobble.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "games/infinite_infection/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstdint>

namespace dilemma::infinite_infection::lane_wobble {

namespace {

constexpr CodeSite wobble_entry{0x83D40, {0x55, 0x8B, 0xEC, 0x83, 0xE4}};
constexpr std::array wobble_exits{
    CodeSite{0x83E1B, {0xD9, 0x04, 0x24, 0x8B, 0xE5}},
    CodeSite{0x83E5A, {0xD9, 0x04, 0x24, 0x8B, 0xE5}},
    CodeSite{0x83EE1, {0xD9, 0x04, 0x24, 0x8B, 0xE5}},
};

constexpr Field<float> angle_now{0x18};
constexpr Field<float> angle_before{0x1C};
constexpr Field<float> swing{0x20};
constexpr Field<std::int32_t> swing_updates_left{0x24};

struct Snapshot {
    float now = 0.0f;
    float before = 0.0f;
    float swing = 0.0f;
    std::int32_t updates_left = 0;
};

Snapshot g_snapshot;
safetyhook::MidHook g_entry_hook;
std::array<safetyhook::MidHook, wobble_exits.size()> g_exit_hooks;

void on_wobble_entry(safetyhook::Context& ctx)
{
    g_snapshot
        = {angle_now.get(ctx.esi), angle_before.get(ctx.esi), swing.get(ctx.esi), swing_updates_left.get(ctx.esi)};
}

void on_wobble_exit(safetyhook::Context& ctx)
{
    if (machine_handover::frame_start(frame_loop::updates())) {
        return;
    }
    angle_now.set(ctx.esi, g_snapshot.now);
    angle_before.set(ctx.esi, g_snapshot.before);
    swing.set(ctx.esi, g_snapshot.swing);
    if (g_snapshot.updates_left == 0) {
        swing_updates_left.set(ctx.esi, 0);
    }
}

}

bool install()
{
    if (!game::matches(wobble_entry)
        || !std::ranges::all_of(wobble_exits, [](const CodeSite& site) { return game::matches(site); })) {
        return false;
    }
    g_entry_hook = game::mid_hook_at(wobble_entry, on_wobble_entry);
    bool hooked = static_cast<bool>(g_entry_hook);
    for (std::size_t i = 0; i < wobble_exits.size(); ++i) {
        g_exit_hooks[i] = game::mid_hook_at(wobble_exits[i], on_wobble_exit);
        hooked = hooked && static_cast<bool>(g_exit_hooks[i]);
    }
    return hooked;
}

}
