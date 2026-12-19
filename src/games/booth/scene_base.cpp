#include "games/booth/scene_base.h"

#include "core/rtti.h"
#include "features/closed_screens.h"
#include "features/machine_handover.h"
#include "features/resumed_tasks.h"
#include "features/scene_phases.h"
#include "features/task_attaches.h"
#include "games/booth/frame_loop.h"
#include "games/booth/state_frames.h"
#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <unordered_map>

namespace dilemma::booth::scene_base {

namespace {

constexpr CodeSite scene_task_update{0x7C460, {0x83, 0xEC, 0x0C, 0x56, 0x8B}};
constexpr CodeSite scene_update{0x79D40, {0x51, 0x53, 0x56, 0x8B, 0xF1}};
constexpr CodeSite music_select_scene_update{0x4C100, {0x53, 0x56, 0x8B, 0xF1, 0x8B}};
constexpr CodeSite game_scene_update{0x550B0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}};
constexpr CodeSite task_resumed{0x7ADE7, {0x6A, 0x04, 0x8B, 0xC3, 0xE8}};
constexpr CodeSite task_dispatch{0x7AAF2, {0x8B, 0xC7, 0xE8, 0x77, 0x50}};
constexpr CodeSite task_draw{0x7AC59, {0x8B, 0x10, 0x8B, 0xC8, 0x8B}};
constexpr CodeSite task_closed{0x7A970, {0x8B, 0x06, 0x8B, 0x50, 0x1C}};
constexpr CodeSite task_attach_call{0x7AB1A, {0x8B, 0x10, 0x8B, 0xC8, 0x8B}};
constexpr CodeSite task_attached{0x7AB26, {0x8B, 0xC7, 0xE8, 0x43, 0x50}};
constexpr CodeSite task_dispatched{0x7AB4D, {0x8B, 0xC7, 0xE8, 0x1C, 0x50}};
constexpr std::uintptr_t task_dispatch_attach = 0x7AB0D;
constexpr std::uintptr_t task_dispatch_next = 0x7AB4D;
constexpr std::uintptr_t task_draw_next = 0x7AC62;
constexpr game::Global<std::int32_t> scene_updates_since_attach{0x5433008};
constexpr Field<std::int32_t> scene_task_id{0xC};
constexpr Field<std::int32_t> scene_task_state{0x14};
constexpr std::int32_t task_state_resumed = 4;
constexpr Field<std::uintptr_t> task_list_cursor{0x8};
constexpr game::Function<std::uintptr_t(__stdcall*)(std::uintptr_t)> task_at_cursor{0x7A3C0};
constexpr game::Function<std::int32_t(__stdcall*)(std::uintptr_t)> task_state_at_cursor{0x7A3F0};
constexpr std::int32_t task_state_created = 1;
constexpr game::Global<std::uint8_t> base_flow_type{0x103C98};
constexpr game::Global<std::uint8_t> app_main_flow_type{0x104834};

safetyhook::InlineHook g_scene_task_update_hook;
enum class SceneRegister {
    esi,
    edi
};

struct PhaseSwitch {
    CodeSite site;
    SceneRegister scene;
    std::uintptr_t end;
};

constexpr std::array phase_switches{
    PhaseSwitch{{0x79D4D, {0x83, 0xF8, 0x05, 0x77, 0x33}}, SceneRegister::esi, 0x79D85},
    PhaseSwitch{{0x4C116, {0x83, 0xF9, 0x05, 0x77, 0x7F}}, SceneRegister::esi, 0x4C19A},
    PhaseSwitch{{0x55118, {0x83, 0xF8, 0x05, 0x0F, 0x87}}, SceneRegister::edi, 0x553FE},
    PhaseSwitch{{0x34D07, {0x8B, 0x47, 0x2C, 0x2B, 0xC3}}, SceneRegister::edi, 0x34E95},
};

struct SceneUpdate {
    CodeSite site;
    safetyhook::InlineHook hook;
};

std::array<SceneUpdate, 3> g_scene_updates{
    SceneUpdate{scene_update, {}}, SceneUpdate{music_select_scene_update, {}}, SceneUpdate{game_scene_update, {}}};
std::array<safetyhook::MidHook, phase_switches.size()> g_phase_switch_hooks;
safetyhook::MidHook g_task_resumed_hook;
safetyhook::MidHook g_task_dispatch_hook;
safetyhook::MidHook g_task_draw_hook;
safetyhook::MidHook g_task_closed_hook;
safetyhook::MidHook g_task_attach_call_hook;
safetyhook::MidHook g_task_attached_hook;
safetyhook::MidHook g_task_dispatched_hook;
task_attaches::TaskAttaches g_task_attaches;
closed_screens::ClosedScreens g_closed_screens;
std::unordered_map<std::uintptr_t, bool> g_flow_vtables;

template <std::size_t Index> int __fastcall hooked_scene_update(std::uintptr_t scene, void*, int a, int b)
{
    return scene_phases::update_holding_phase_switch_for_the_frame(
        g_scene_updates[Index].hook, {scene, a, b}, frame_loop::updates());
}

constexpr std::array scene_update_hooks{&hooked_scene_update<0>, &hooked_scene_update<1>, &hooked_scene_update<2>};

template <std::size_t Index> void skip_held_phase_switch(safetyhook::Context& context)
{
    const PhaseSwitch& phase_switch = phase_switches[Index];
    const std::uintptr_t scene = phase_switch.scene == SceneRegister::esi ? context.esi : context.edi;
    if (scene_phases::phase_switch_held(scene, frame_loop::updates())) {
        context.eip = game::address(phase_switch.end);
    }
}

constexpr std::array<safetyhook::MidHookFn, phase_switches.size()> phase_switch_skips{
    skip_held_phase_switch<0>, skip_held_phase_switch<1>, skip_held_phase_switch<2>, skip_held_phase_switch<3>};

bool sites_match()
{
    constexpr std::array required_sites{scene_task_update, task_resumed, task_dispatch, task_draw, task_closed,
        task_attach_call, task_attached, task_dispatched};
    return std::ranges::all_of(required_sites, [](const CodeSite& site) { return game::matches(site); })
        && std::ranges::all_of(g_scene_updates, [](const SceneUpdate& update) { return game::matches(update.site); })
        && std::ranges::all_of(phase_switches, [](const PhaseSwitch& entry) { return game::matches(entry.site); });
}

bool install_scene_phases()
{
    bool installed = true;
    for (std::size_t index = 0; index < g_scene_updates.size(); ++index) {
        g_scene_updates[index].hook = game::inline_hook_at(g_scene_updates[index].site, scene_update_hooks[index]);
        installed = installed && g_scene_updates[index].hook;
    }
    for (std::size_t index = 0; index < phase_switches.size(); ++index) {
        g_phase_switch_hooks[index] = game::mid_hook_at(phase_switches[index].site, phase_switch_skips[index]);
        installed = installed && g_phase_switch_hooks[index];
    }
    return installed;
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

void on_task_draw(safetyhook::Context& context)
{
    if (g_task_attaches.held(context.eax)) {
        context.eip = game::address(task_draw_next);
    } else if (!is_flow(context.eax)) {
        g_closed_screens.drawn(context.eax, frame_loop::updates());
    }
}

void on_task_closed(safetyhook::Context& context)
{
    g_closed_screens.closed(context.esi, frame_loop::updates());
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
    if (!sites_match()) {
        return false;
    }
    g_scene_task_update_hook = game::inline_hook_at(scene_task_update, &hooked_scene_task_update);
    g_task_resumed_hook = game::mid_hook_at(task_resumed, on_task_resumed);
    g_task_dispatch_hook = game::mid_hook_at(task_dispatch, on_task_dispatch);
    g_task_draw_hook = game::mid_hook_at(task_draw, on_task_draw);
    g_task_closed_hook = game::mid_hook_at(task_closed, on_task_closed);
    g_task_attach_call_hook = game::mid_hook_at(task_attach_call, on_task_attach_call);
    g_task_attached_hook = game::mid_hook_at(task_attached, on_task_attach_return);
    g_task_dispatched_hook = game::mid_hook_at(task_dispatched, on_task_attach_return);
    const bool attach_hooks = g_task_attach_call_hook && g_task_attached_hook && g_task_dispatched_hook;
    return install_scene_phases() && attach_hooks && g_scene_task_update_hook && g_task_resumed_hook
        && g_task_dispatch_hook && g_task_draw_hook && g_task_closed_hook;
}

bool keeps_last_picture(std::uint64_t update)
{
    return g_closed_screens.keeps_last_picture(update);
}

}
