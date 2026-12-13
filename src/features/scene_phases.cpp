#include "features/scene_phases.h"

#include "core/memory.h"

#include <unordered_map>

namespace dilemma::scene_phases {

namespace {

namespace CBaseScene {
constexpr Field<std::int32_t> phase{0x2C};
}

struct PhaseEntry {
    std::int32_t phase;
    std::uint64_t entered;
};

std::unordered_map<std::uintptr_t, PhaseEntry> g_phase_entered;

bool pass_through_phase(std::int32_t phase)
{
    return phase % 2 == 0;
}

}

int update_holding_pass_through_phases(safetyhook::InlineHook& hook, const SceneUpdate& call, std::uint64_t update)
{
    const std::uintptr_t scene = call.scene;
    const std::int32_t phase = CBaseScene::phase.get(scene);
    PhaseEntry& entry = g_phase_entered[scene];
    if (entry.phase != phase) {
        entry = {phase, update};
    }
    const int result = hook.thiscall<int>(scene, call.a, call.b);
    const std::int32_t next = CBaseScene::phase.get(scene);
    if (next == phase) {
        return result;
    }
    if (pass_through_phase(phase) && next == phase + 1 && entry.entered == update) {
        CBaseScene::phase.set(scene, phase);
        return result;
    }
    entry = {next, update + 1};
    return result;
}

}
