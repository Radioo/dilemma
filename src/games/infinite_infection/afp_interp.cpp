#include "games/infinite_infection/afp_interp.h"

#include "core/afp_timeline.h"
#include "features/afp_frame_passes.h"
#include "games/infinite_infection/afp_layout.h"
#include "games/infinite_infection/frame_loop.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace dilemma::infinite_infection::afp_interp {

namespace {

using namespace afp_layout;

constexpr afp_pose::Matrix3d identity_matrix{
    1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f};
constexpr int next_frame = 1;

struct Swapped {
    std::uintptr_t obj;
    object::PoseBlock saved;
    std::uint32_t placed_fields;
};

using ClipFrames = std::unordered_map<std::uintptr_t, std::uint16_t>;

std::unordered_map<std::uintptr_t, afp_timeline::LayerTracks> g_layers;
afp_frame_passes::FramePasses g_frame_passes;
safetyhook::InlineHook g_advance_hook;
safetyhook::InlineHook g_draw_hook;
safetyhook::InlineHook g_create_hook;

afp_pose::Pose read_pose(std::uintptr_t obj)
{
    afp_pose::Pose pose;
    pose.character = static_cast<std::uint32_t>(object::character.get(obj));
    pose.depth = object::depth.get(obj);
    pose.has_matrix3d = true;
    pose.matrix3d = object::matrix_identity.get(obj) != 0 ? identity_matrix : object::matrix.get(obj);
    if (object::has_anchor.get(obj) != 0) {
        const std::array<float, 3> anchor = object::anchor.get(obj);
        pose.anchor = {anchor[0], anchor[1]};
        pose.anchor_z = anchor[2];
    }
    if ((object::placed_fields.get(obj) & object::placed_color) != 0) {
        pose.has_color = true;
        pose.color = object::color.get(obj);
    }
    return pose;
}

void write_target(std::uintptr_t obj, const afp_pose::Pose& pose)
{
    object::matrix.set(obj, pose.matrix3d);
    object::matrix_identity.set(obj, 0);
    object::anchor.set(obj, {pose.anchor[0], pose.anchor[1], pose.anchor_z});
    object::has_anchor.set(obj, 1);
    if (pose.has_color) {
        object::color.set(obj, pose.color);
        object::placed_fields.set(obj, object::placed_fields.get(obj) | object::placed_color);
    }
}

void restore_live(const Swapped& entry)
{
    object::pose_block.set(entry.obj, entry.saved);
    const std::uint32_t kept = object::placed_fields.get(entry.obj) & ~object::placed_color;
    object::placed_fields.set(entry.obj, kept | (entry.placed_fields & object::placed_color));
}

bool script_controlled(std::uintptr_t obj)
{
    return (object::flags.get(obj) & object::script_controlled) != 0;
}

template <typename Visit> void for_each_object(std::uintptr_t first, Visit& visit)
{
    for (std::uintptr_t obj = first; obj != 0; obj = object::next.get(obj)) {
        if ((object::flags.get(obj) & object::dead) != 0) {
            continue;
        }
        visit(obj);
        for_each_object(object::first_child.get(obj), visit);
    }
}

template <typename Visit> void for_each_layer_object(std::uintptr_t layer, Visit visit)
{
    for_each_object(layer::root_clip.get(layer), visit);
}

std::vector<afp_timeline::Sample> samples(std::uintptr_t layer)
{
    std::vector<afp_timeline::Sample> samples;
    for_each_layer_object(layer, [&](std::uintptr_t obj) {
        samples.push_back({obj, object::parent.get(obj), script_controlled(obj), read_pose(obj)});
    });
    return samples;
}

ClipFrames clip_frames(std::uintptr_t layer)
{
    ClipFrames frames;
    for_each_layer_object(layer, [&](std::uintptr_t obj) { frames.emplace(obj, object::frame.get(obj)); });
    return frames;
}

void mark_jumped_clips(afp_timeline::LayerTracks& tracks, const ClipFrames& before, std::uintptr_t layer)
{
    for_each_layer_object(layer, [&](std::uintptr_t obj) {
        const auto found = before.find(obj);
        if (found == before.end()) {
            return;
        }
        const int from = found->second;
        const int to = object::frame.get(obj);
        if (to != from && to != from + next_frame) {
            tracks.mark_jumped(obj);
        }
    });
}

afp_timeline::LayerTiming timing(std::uintptr_t layer)
{
    return {layer::fps.get(layer), layer::speed.get(layer), (layer::attributes.get(layer) & layer::frozen) != 0,
        layer::accumulator.get(layer)};
}

int __cdecl hooked_advance(std::uintptr_t layer, std::uintptr_t unused, float dt)
{
    const register_calls::EaxFloatCall call{.eax = layer, .first = unused, .second = dt};
    const std::uintptr_t original = g_advance_hook.trampoline().address();
    if (layer == 0) {
        return register_calls::eax_of_eax_float_call(original, call);
    }
    const afp_frame_passes::PassAdvance pass
        = g_frame_passes.plan({.layer = layer, .timing = timing(layer), .dt = dt, .update = frame_loop::updates()});
    layer::accumulator.set(layer, pass.accumulator);
    afp_timeline::LayerTracks& tracks = g_layers[layer];
    tracks.begin_advance(samples(layer));
    const ClipFrames frames_before = clip_frames(layer);
    const register_calls::EaxFloatCall pass_call{.eax = layer, .first = unused, .second = pass.dt};
    const int result = register_calls::eax_of_eax_float_call(original, pass_call);
    g_frame_passes.advanced(layer, layer::accumulator.get(layer));
    mark_jumped_clips(tracks, frames_before, layer);
    tracks.end_advance(afp_timeline::frame_steps(timing(layer), pass.dt, pass.accumulator), samples(layer));
    return result;
}

__declspec(naked) void advance_thunk()
{
    __asm {
        push dword ptr [esp + 8]
        push dword ptr [esp + 8]
        push eax
        call hooked_advance
        add esp, 12
        ret
    }
}

std::vector<Swapped> show_targets(std::uintptr_t layer)
{
    std::vector<Swapped> swapped;
    const auto found = g_layers.find(layer);
    if (found == g_layers.end()) {
        return swapped;
    }
    const float alpha = afp_timeline::alpha(timing(layer));
    for_each_layer_object(layer, [&](std::uintptr_t obj) {
        if (auto target = found->second.draw_pose(obj, read_pose(obj), alpha)) {
            swapped.push_back({obj, object::pose_block.get(obj), object::placed_fields.get(obj)});
            write_target(obj, *target);
        }
    });
    return swapped;
}

int __cdecl hooked_draw(std::uintptr_t layer)
{
    const std::uintptr_t original = g_draw_hook.trampoline().address();
    if (layer == 0) {
        return register_calls::eax_of_eax_call(original, layer);
    }
    const std::vector<Swapped> swapped = show_targets(layer);
    const int result = register_calls::eax_of_eax_call(original, layer);
    for (const Swapped& entry : swapped) {
        restore_live(entry);
    }
    return result;
}

__declspec(naked) void draw_thunk()
{
    __asm {
        push eax
        call hooked_draw
        add esp, 4
        ret
    }
}

std::uintptr_t __cdecl hooked_create()
{
    const auto obj = g_create_hook.ccall<std::uintptr_t>();
    for (auto& [layer, tracks] : g_layers) {
        tracks.forget(obj);
    }
    return obj;
}

}

bool install(HMODULE libafp_module)
{
    const std::uintptr_t libafp = game::module_base(libafp_module);
    for (const CodeSite* site : {&code::layer_advance, &code::layer_draw, &code::object_create}) {
        if (!site->matches(libafp)) {
            return false;
        }
    }
    g_create_hook = game::inline_hook_address(code::object_create.address(libafp), &hooked_create);
    g_advance_hook = game::inline_hook_address(code::layer_advance.address(libafp), &advance_thunk);
    g_draw_hook = game::inline_hook_address(code::layer_draw.address(libafp), &draw_thunk);
    return static_cast<bool>(g_create_hook) && static_cast<bool>(g_advance_hook) && static_cast<bool>(g_draw_hook);
}

}
