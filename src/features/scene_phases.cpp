#include "features/scene_phases.h"

#include "core/memory.h"
#include "features/machine_handover.h"

#include <unordered_map>

namespace dilemma::scene_phases {

namespace {

namespace CBaseScene {
constexpr Field<std::int32_t> phase{0x2C};
}

struct PhaseChange {
    std::int32_t from;
    std::uint64_t update;
};

std::unordered_map<std::uintptr_t, PhaseChange> g_phase_changes;

}

int update_holding_phase_switch_for_the_frame(
    safetyhook::InlineHook& hook, const SceneUpdate& call, std::uint64_t update)
{
    const std::uintptr_t scene = call.scene;
    if (phase_switch_held(scene, update)) {
        CBaseScene::phase.set(scene, g_phase_changes.at(scene).from);
        return hook.thiscall<int>(scene, call.a, call.b);
    }
    const std::int32_t phase = CBaseScene::phase.get(scene);
    const int result = hook.thiscall<int>(scene, call.a, call.b);
    if (CBaseScene::phase.get(scene) != phase) {
        g_phase_changes[scene] = {phase, update};
    }
    return result;
}

bool phase_switch_held(std::uintptr_t scene, std::uint64_t update)
{
    const auto change = g_phase_changes.find(scene);
    return change != g_phase_changes.end() && machine_handover::later_in_same_frame(change->second.update, update);
}

}
