#pragma once

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::scene_phases {

struct SceneUpdate {
    std::uintptr_t scene;
    int a;
    int b;
};

int update_holding_pass_through_phases(safetyhook::InlineHook& hook, const SceneUpdate& call, std::uint64_t update);

}
