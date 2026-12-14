#pragma once

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::scene_phases {

struct SceneUpdate {
    std::uintptr_t scene;
    int a;
    int b;
};

int update_holding_phase_switch_for_the_frame(
    safetyhook::InlineHook& hook, const SceneUpdate& call, std::uint64_t update);

[[nodiscard]] bool phase_switch_held(std::uintptr_t scene, std::uint64_t update);

}
