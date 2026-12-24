#include "features/afp_pose_reads.h"

#include "core/afp_clip_params.h"
#include "hook/game_module.h"
#include "hook/stack_values.h"

#include <safetyhook.hpp>

#include <cstdint>
#include <optional>
#include <utility>

namespace dilemma::afp_pose_reads {

namespace {

struct State {
    std::uintptr_t libafp;
    Query query;
    afp_halfway::HalfwayPoses* poses;
    UpdateCount updates;
    bool shown = false;
    std::uintptr_t stale_clip = 0;
};

std::optional<State> g_state;
safetyhook::MidHook g_layer_entered_hook;
safetyhook::MidHook g_answered_hook;

void measure_again(const State& state, std::uintptr_t clip)
{
    if (state.query.bounds_cache) {
        const auto before_last_change
            = static_cast<std::uint16_t>(state.query.bounds_cache->changes.get(state.libafp) - 1);
        state.query.bounds_cache->changes_seen.set(clip, before_last_change);
    }
}

void on_layer_entered(safetyhook::Context& ctx)
{
    State& state = *g_state;
    const auto mode = game::stack_value<std::uint32_t>(ctx, state.query.mode_on_stack);
    const bool bounds = afp_clip_params::reads_bounds(mode);
    if (!bounds && !afp_clip_params::reads_global_pose(mode)) {
        return;
    }
    const std::uintptr_t clip = clip_in(state.query.clip_register, ctx);
    state.shown = state.poses->show(state.query.current_layer.get(state.libafp), state.updates(),
        PoseUse::measured_by_game, {.clip = clip, .with_children = bounds});
    if (bounds && state.shown) {
        state.stale_clip = clip;
        measure_again(state, state.stale_clip);
    }
}

void on_answered(safetyhook::Context&)
{
    State& state = *g_state;
    if (std::exchange(state.shown, false)) {
        state.poses->restore();
    }
    if (const std::uintptr_t clip = std::exchange(state.stale_clip, 0); clip != 0) {
        measure_again(state, clip);
    }
}

}

#ifdef _M_X64
std::uintptr_t clip_in(ClipRegister, const safetyhook::Context& ctx)
{
    return ctx.rbx;
}
#else
std::uintptr_t clip_in(ClipRegister clip_register, const safetyhook::Context& ctx)
{
    switch (clip_register) {
    case ClipRegister::ebx:
        return ctx.ebx;
    case ClipRegister::edi:
        return ctx.edi;
    default:
        return ctx.ebp;
    }
}
#endif

bool install(std::uintptr_t libafp, const Query& query, afp_halfway::HalfwayPoses& poses, UpdateCount updates)
{
    if (!query.layer_entered.matches(libafp) || !query.answered.matches(libafp)) {
        return false;
    }
    g_state = State{.libafp = libafp, .query = query, .poses = &poses, .updates = updates};
    g_answered_hook = game::mid_hook_address(query.answered.address(libafp), on_answered);
    g_layer_entered_hook = game::mid_hook_address(query.layer_entered.address(libafp), on_layer_entered);
    return static_cast<bool>(g_answered_hook) && static_cast<bool>(g_layer_entered_hook);
}

}
