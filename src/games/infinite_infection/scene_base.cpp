#include "games/infinite_infection/scene_base.h"

#include "core/rtti.h"
#include "features/machine_handover.h"
#include "features/resumed_tasks.h"
#include "features/scene_phases.h"
#include "features/task_attaches.h"
#include "games/infinite_infection/frame_loop.h"
#include "games/infinite_infection/state_frames.h"
#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <unordered_map>

namespace dilemma::infinite_infection::scene_base {

namespace {

constexpr CodeSite scene_update{0xD5240, {0x53, 0x56, 0x57, 0x8B, 0xF9}};
constexpr CodeSite game_scene_update{0x88980, {0x55, 0x56, 0x57, 0x8B, 0xF9}};
constexpr CodeSite scene_task_update{0xD78C0, {0x83, 0xEC, 0x0C, 0x56, 0x8B}};
constexpr CodeSite task_resumed{0xD6307, {0x6A, 0x04, 0x8B, 0xC3, 0xE8}};
constexpr std::uintptr_t scene_phase_switch_end = 0xD5285;
constexpr std::uintptr_t game_scene_phase_switch_end = 0x88AD0;
constexpr std::uintptr_t demo_scene_phase_switch_end = 0x6D983;
constexpr CodeSite game_screen_finished{0x8A390, {0x53, 0x56, 0x8B, 0xF1, 0xE8}};
constexpr Field<std::uintptr_t> game_screen_play{0x1C};
constexpr Field<std::int32_t> play_stage{0x04};
constexpr std::int32_t play_stage_ended = 4;
constexpr game::Global<std::int32_t> scene_updates_since_attach{0x5BD3554};
constexpr Field<std::int32_t> scene_task_id{0xC};
constexpr Field<std::int32_t> scene_task_state{0x14};
constexpr std::int32_t task_state_resumed = 4;
constexpr CodeSite task_attach_call{0xD6040, {0x8B, 0x10, 0x8B, 0xC8, 0x8B}};
constexpr CodeSite task_attached{0xD604C, {0x8B, 0xC7, 0xE8, 0x0D, 0x3C}};
constexpr CodeSite task_dispatched{0xD6073, {0x8B, 0xC7, 0xE8, 0xE6, 0x3B}};
constexpr CodeSite task_dispatch{0xD6018, {0x8B, 0xC7, 0xE8, 0x41, 0x3C}};
constexpr CodeSite task_draw{0xD6179, {0x8B, 0x10, 0x8B, 0xC8, 0x8B}};
constexpr std::uintptr_t task_dispatch_attach = 0xD6033;
constexpr std::uintptr_t task_dispatch_next = 0xD6073;
constexpr std::uintptr_t task_draw_next = 0xD6182;
constexpr Field<std::uintptr_t> task_list_cursor{0x8};
constexpr game::Function<std::uintptr_t(__stdcall*)(std::uintptr_t)> task_at_cursor{0xD58F0};
constexpr game::Function<std::int32_t(__stdcall*)(std::uintptr_t)> task_state_at_cursor{0xD5920};
constexpr std::int32_t task_state_created = 1;
constexpr game::Global<std::uint8_t> base_flow_type{0x182308};
constexpr game::Global<std::uint8_t> app_main_flow_type{0x183550};

safetyhook::InlineHook g_scene_update_hook;
safetyhook::InlineHook g_game_scene_update_hook;
safetyhook::InlineHook g_scene_task_update_hook;
safetyhook::MidHook g_task_resumed_hook;
safetyhook::InlineHook g_game_screen_finished_hook;
safetyhook::MidHook g_task_attach_call_hook;
safetyhook::MidHook g_task_attached_hook;
safetyhook::MidHook g_task_dispatched_hook;
safetyhook::MidHook g_task_dispatch_hook;
safetyhook::MidHook g_task_draw_hook;
task_attaches::TaskAttaches g_task_attaches;
std::unordered_map<std::uintptr_t, bool> g_flow_vtables;
std::optional<std::uint64_t> g_play_ended_update;

int __fastcall hooked_scene_update(std::uintptr_t scene, void*, int a, int b)
{
    return scene_phases::update_holding_phase_switch_for_the_frame(
        g_scene_update_hook, {scene, a, b}, frame_loop::updates());
}

int __fastcall hooked_game_scene_update(std::uintptr_t scene, void*, int a, int b)
{
    return scene_phases::update_holding_phase_switch_for_the_frame(
        g_game_scene_update_hook, {scene, a, b}, frame_loop::updates());
}

template <std::uintptr_t SwitchEnd> void skip_held_phase_switch(safetyhook::Context& context)
{
    if (scene_phases::phase_switch_held(context.edi, frame_loop::updates())) {
        context.eip = game::address(SwitchEnd);
    }
}

struct PhaseSwitch {
    CodeSite site;
    safetyhook::MidHookFn skip;
};

constexpr std::array phase_switches{
    PhaseSwitch{{0xD524D, {0x83, 0xF8, 0x05, 0x77, 0x33}}, skip_held_phase_switch<scene_phase_switch_end>},
    PhaseSwitch{{0x8899C, {0x83, 0xF8, 0x05, 0x0F, 0x87}}, skip_held_phase_switch<game_scene_phase_switch_end>},
    PhaseSwitch{{0x6D8C6, {0x8B, 0x47, 0x2C, 0x83, 0xE8}}, skip_held_phase_switch<demo_scene_phase_switch_end>},
};

std::array<safetyhook::MidHook, phase_switches.size()> g_phase_switch_hooks;

bool phase_switches_match()
{
    return std::ranges::all_of(
        phase_switches, [](const PhaseSwitch& phase_switch) { return game::matches(phase_switch.site); });
}

bool install_phase_switches()
{
    for (std::size_t i = 0; i < phase_switches.size(); ++i) {
        g_phase_switch_hooks[i] = game::mid_hook_at(phase_switches[i].site, phase_switches[i].skip);
        if (!g_phase_switch_hooks[i]) {
            return false;
        }
    }
    return true;
}

int __fastcall hooked_game_screen_finished(std::uintptr_t screen, void*)
{
    const std::uintptr_t play = game_screen_play.get(screen);
    const bool ended_before = play_stage.get(play) == play_stage_ended;
    const int finished = g_game_screen_finished_hook.thiscall<int>(screen);
    const std::uint64_t update = frame_loop::updates();
    if (!ended_before && play_stage.get(play) == play_stage_ended) {
        g_play_ended_update = update;
    }
    if (finished != 0 && g_play_ended_update && machine_handover::later_in_same_frame(*g_play_ended_update, update)) {
        return 0;
    }
    return finished;
}

void on_task_resumed(safetyhook::Context& context)
{
    resumed_tasks::note_resume(static_cast<std::int32_t>(context.esi), frame_loop::updates());
}

void on_task_attach_call(safetyhook::Context&)
{
    state_frames::count_runs_as_frames(true);
}

void on_task_attach_return(safetyhook::Context&)
{
    state_frames::count_runs_as_frames(false);
}

void on_task_dispatch(safetyhook::Context& context)
{
    const std::uintptr_t cursor = task_list_cursor.get(context.edi);
    const std::uintptr_t task = task_at_cursor.get()(cursor);
    const bool created = task_state_at_cursor.get()(cursor) == task_state_created;
    const task_attaches::Dispatch dispatch = g_task_attaches.dispatch(task, created, frame_loop::updates());
    if (dispatch == task_attaches::Dispatch::hold) {
        context.eip = game::address(task_dispatch_next);
    }
    if (dispatch == task_attaches::Dispatch::attach) {
        context.eip = game::address(task_dispatch_attach);
    }
}

void on_task_draw(safetyhook::Context& context)
{
    if (g_task_attaches.held(context.eax)) {
        context.eip = game::address(task_draw_next);
    }
}

int update_as_resumed(std::uintptr_t scene)
{
    const std::int32_t settled_state = scene_task_state.get(scene);
    scene_task_state.set(scene, task_state_resumed);
    const int result = g_scene_task_update_hook.thiscall<int>(scene);
    scene_task_state.set(scene, settled_state);
    return result;
}

bool is_flow(std::uintptr_t sequence)
{
    const auto vtable = read<std::uintptr_t>(sequence);
    const auto known = g_flow_vtables.find(vtable);
    if (known != g_flow_vtables.end()) {
        return known->second;
    }
    const std::array flow_types{base_flow_type.address(), app_main_flow_type.address()};
    return g_flow_vtables[vtable] = rtti::derives_from(sequence, flow_types);
}

bool waits_for_frame_start(std::uintptr_t scene, std::uint64_t update)
{
    if (machine_handover::frame_start(update)) {
        return false;
    }
    return scene_updates_since_attach.get() == 0 || is_flow(scene);
}

int __fastcall hooked_scene_task_update(std::uintptr_t scene, void*)
{
    const std::uint64_t update = frame_loop::updates();
    if (waits_for_frame_start(scene, update)) {
        return 0;
    }
    const resumed_tasks::Turn turn = resumed_tasks::take_turn(scene_task_id.get(scene), update);
    if (turn == resumed_tasks::Turn::held) {
        return 0;
    }
    if (turn == resumed_tasks::Turn::free) {
        return g_scene_task_update_hook.thiscall<int>(scene);
    }
    return update_as_resumed(scene);
}

}

bool install()
{
    constexpr std::array required_sites{scene_update, game_scene_update, scene_task_update, task_resumed,
        game_screen_finished, task_dispatch, task_draw, task_attach_call, task_attached, task_dispatched};
    for (const CodeSite& site : required_sites) {
        if (!game::matches(site)) {
            return false;
        }
    }
    if (!phase_switches_match() || !install_phase_switches()) {
        return false;
    }
    g_scene_update_hook = game::inline_hook_at(scene_update, &hooked_scene_update);
    g_game_scene_update_hook = game::inline_hook_at(game_scene_update, &hooked_game_scene_update);
    g_scene_task_update_hook = game::inline_hook_at(scene_task_update, &hooked_scene_task_update);
    g_game_screen_finished_hook = game::inline_hook_at(game_screen_finished, &hooked_game_screen_finished);
    g_task_resumed_hook = game::mid_hook_at(task_resumed, on_task_resumed);
    g_task_attach_call_hook = game::mid_hook_at(task_attach_call, on_task_attach_call);
    g_task_attached_hook = game::mid_hook_at(task_attached, on_task_attach_return);
    g_task_dispatched_hook = game::mid_hook_at(task_dispatched, on_task_attach_return);
    g_task_dispatch_hook = game::mid_hook_at(task_dispatch, on_task_dispatch);
    g_task_draw_hook = game::mid_hook_at(task_draw, on_task_draw);
    const bool inline_hooks
        = g_scene_update_hook && g_game_scene_update_hook && g_scene_task_update_hook && g_game_screen_finished_hook;
    const bool attach_hooks = g_task_attach_call_hook && g_task_attached_hook && g_task_dispatched_hook;
    return inline_hooks && attach_hooks && g_task_resumed_hook && g_task_dispatch_hook && g_task_draw_hook;
}

}
