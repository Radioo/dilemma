#include "games/booth/frame_loop.h"

#include "core/tick_grid.h"
#include "features/machine_handover.h"
#include "games/booth/afp_interp.h"
#include "games/booth/frame_pools.h"
#include "games/booth/game_layout.h"
#include "games/booth/scene_base.h"
#include "games/booth/state_frames.h"
#include "hook/game_log.h"
#include "hook/qpc_wait.h"

#include <algorithm>
#include <windows.h>

#include <array>
#include <cstdint>
#include <format>
#include <memory>

namespace dilemma::booth::frame_loop {

namespace {

using namespace layout;

constexpr CodeSite pass_start{0x1BCB, {0xE8, 0xF0, 0xBF, 0x07, 0x00}};
constexpr CodeSite afp_render_call{0x1C71, {0xFF, 0x15, 0x00, 0x25, 0x0C}};
constexpr std::uintptr_t after_afp_render_call = 0x1C77;
constexpr CodeSite render_call{0x1D0B, {0xE8, 0x80, 0x00, 0x00, 0x00}};
constexpr CodeSite after_render{0x1D10, {0xF6, 0x05, 0x5C, 0x81, 0x10}};
constexpr CodeSite scene_transitions{0x1E95, {0xE8, 0xE6, 0x8D, 0x07, 0x00}};
constexpr std::uintptr_t scene_transitions_skip = 0x1E9A;
constexpr CodeSite limiter_wait{0x1ECF, {0xE8, 0xAC, 0x2F, 0x07, 0x00}};
constexpr std::uintptr_t limiter_wait_skip = 0x1ED4;
constexpr CodeSite before_present{0x1EE6, {0xB8, 0x04, 0x59, 0x0C, 0x10}};
constexpr std::uintptr_t present_skip = 0x1F0F;
constexpr CodeSite prim_release{0x902DD, {0x25, 0xFF, 0xFF, 0xFF, 0xBF}};
constexpr std::uintptr_t prim_release_skip = 0x902E5;
constexpr std::array required_sites{pass_start, afp_render_call, render_call, after_render, scene_transitions,
    limiter_wait, before_present, prim_release};
constexpr int updates_per_game_step = 2;

struct State {
    TickGrid grid;
    FramePools pools;
    QpcWait wait;
    bool tick_started = false;
    bool afp_interpolation = false;
    bool reported_install = false;
    std::uint64_t updates = 0;
};

std::unique_ptr<State> g_state;

safetyhook::MidHook g_pass_start_hook;
safetyhook::MidHook g_afp_render_hook;
safetyhook::MidHook g_render_hook;
safetyhook::MidHook g_after_render_hook;
safetyhook::MidHook g_transitions_hook;
safetyhook::MidHook g_limiter_hook;
safetyhook::MidHook g_before_present_hook;
safetyhook::MidHook g_release_hook;

bool in_gameplay()
{
    return globals::gameplay.get() != 0;
}

std::int64_t game_step_period(bool gameplay, float dt, std::int64_t frequency)
{
    if (gameplay) {
        return static_cast<std::int64_t>(static_cast<double>(dt) * static_cast<double>(frequency));
    }
    const std::int64_t limiter_frames = globals::half_rate.get() != 0 ? 2 : 1;
    return globals::limiter_period.get() * limiter_frames;
}

void on_pass_start(safetyhook::Context&)
{
    State& state = *g_state;
    ++state.updates;
    state_frames::start_update(state.updates);
}

void on_afp_render_call(safetyhook::Context& ctx)
{
    game_log::on_game_thread();
    State& state = *g_state;
    const bool gameplay = in_gameplay();
    const auto game_dt = read<float>(ctx.esp);
    const std::int64_t game_step = game_step_period(gameplay, game_dt, state.wait.frequency());
    state.grid.start_tick(QpcWait::now(), game_step / updates_per_game_step, state.wait.frequency());
    state.tick_started = true;
    if (!state.reported_install) {
        state.reported_install = true;
        game_log::write(std::format("afp interpolation installed: {}", state.afp_interpolation ? 1 : 0));
    }
    if (machine_handover::frame_start(state.updates)) {
        afp_interp::frame_advanced(game_dt);
    } else {
        ctx.eip = game::address(after_afp_render_call);
    }
}

void on_render_call(safetyhook::Context&)
{
    State& state = *g_state;
    if (state.tick_started && state.grid.renders() > 1) {
        state.pools.save();
    }
}

void on_after_render(safetyhook::Context& ctx)
{
    State& state = *g_state;
    if (!state.tick_started) {
        return;
    }
    state.tick_started = false;
    for (int render = 1; render < state.grid.renders(); ++render) {
        state.grid.start_render(render);
        state.pools.restore();
        const std::int32_t markers = globals::profiler_markers.get();
        functions::main_render_frame.get()(static_cast<int>(ctx.edi));
        globals::profiler_markers.set(markers);
    }
    state.grid.finish_tick();
}

void skip_unless_final_render(safetyhook::Context& ctx, std::uintptr_t skip_rva)
{
    if (!g_state->grid.final_render()) {
        ctx.eip = game::address(skip_rva);
    }
}

void on_scene_transitions(safetyhook::Context& ctx)
{
    skip_unless_final_render(ctx, scene_transitions_skip);
}

void on_prim_release(safetyhook::Context& ctx)
{
    skip_unless_final_render(ctx, prim_release_skip);
}

void on_limiter_wait(safetyhook::Context& ctx)
{
    ctx.eip = game::address(limiter_wait_skip);
}

bool skips_present(const State& state)
{
    const bool shown_for_the_whole_frame = scene_base::keeps_last_picture(state.updates + 1);
    return !shown_for_the_whole_frame && state.grid.too_late_to_present(QpcWait::now());
}

void on_before_present(safetyhook::Context& ctx)
{
    const State& state = *g_state;
    if (skips_present(state)) {
        ctx.eip = game::address(present_skip);
        return;
    }
    state.wait.until(state.grid.display_time());
    if (scene_base::keeps_last_picture(state.updates)) {
        ctx.eip = game::address(present_skip);
    }
}

}

bool game_matches()
{
    return std::ranges::all_of(required_sites, [](const CodeSite& site) { return game::matches(site); });
}

bool full_rate()
{
    return g_state != nullptr;
}

std::uint64_t updates()
{
    return g_state ? g_state->updates : 0;
}

void install(bool afp_interpolation)
{
    g_state = std::make_unique<State>();
    State& state = *g_state;
    state.afp_interpolation = afp_interpolation;
    g_transitions_hook = game::mid_hook_at(scene_transitions, on_scene_transitions);
    g_limiter_hook = game::mid_hook_at(limiter_wait, on_limiter_wait);
    g_release_hook = game::mid_hook_at(prim_release, on_prim_release);
    g_before_present_hook = game::mid_hook_at(before_present, on_before_present);
    g_render_hook = game::mid_hook_at(render_call, on_render_call);
    g_after_render_hook = game::mid_hook_at(after_render, on_after_render);
    g_afp_render_hook = game::mid_hook_at(afp_render_call, on_afp_render_call);
    g_pass_start_hook = game::mid_hook_at(pass_start, on_pass_start);
}

}
