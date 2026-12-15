#include "games/booth/afp_interp.h"

#include "hook/game_module.h"

#include "core/afp_timeline.h"
#include "features/afp_frame_passes.h"
#include "games/booth/afp_layout.h"
#include "games/booth/frame_loop.h"

#include <safetyhook.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <unordered_map>
#include <vector>

namespace dilemma::booth::afp_interp {

namespace {

using namespace afp_layout;

struct LayerState {
    afp_timeline::LayerTracks timeline;
    bool stepped_by_game = false;
    float step_alpha = 1.0f;
};

struct Swapped {
    std::uintptr_t obj;
    afp_pose::Pose live;
    afp_pose::Pose target;
    std::uintptr_t color_pointer;
    float fov;
};

struct OpenStep {
    std::uintptr_t clip;
    std::uintptr_t layer;
    int from;
    GameStep step;
};

std::unordered_map<std::uintptr_t, LayerState> g_layers;
std::unordered_map<std::uint32_t, std::uintptr_t> g_layer_by_id;
afp_timeline::LayerTracks* g_advancing = nullptr;
std::optional<GameStep> g_armed_step;
std::optional<OpenStep> g_open_step;
std::vector<afp_pose::ColorTransform> g_color_blocks;
afp_frame_passes::FramePasses g_frame_passes;

safetyhook::InlineHook g_advance_hook;
safetyhook::InlineHook g_draw_hook;
safetyhook::InlineHook g_init_hook;
safetyhook::InlineHook g_goto_hook;
safetyhook::InlineHook g_set_frame_hook;
safetyhook::MidHook g_layer_clear_hook;

afp_pose::Pose read_pose(std::uintptr_t obj)
{
    afp_pose::Pose pose;
    pose.character = object::character.get(obj);
    pose.depth = object::depth.get(obj);
    pose.matrix = object::matrix.get(obj);
    pose.anchor = object::anchor.get(obj);
    if (const std::uintptr_t matrix3d = object::matrix3d.get(obj)) {
        pose.has_matrix3d = true;
        pose.matrix3d = read<afp_pose::Matrix3d>(matrix3d);
    }
    if (const std::uintptr_t color = object::color.get(obj)) {
        pose.has_color = true;
        pose.color = read<afp_pose::ColorTransform>(color);
    }
    if (const std::uintptr_t camera = object::camera.get(obj)) {
        pose.has_camera = true;
        pose.camera = camera::fields.get(camera);
    }
    return pose;
}

void write_geometry(std::uintptr_t obj, const afp_pose::Pose& pose)
{
    object::matrix.set(obj, pose.matrix);
    object::anchor.set(obj, pose.anchor);
    if (pose.has_matrix3d) {
        write(object::matrix3d.get(obj), pose.matrix3d);
    }
    if (pose.has_camera) {
        camera::fields.set(object::camera.get(obj), pose.camera);
    }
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

afp_timeline::LayerTiming timing(std::uintptr_t layer)
{
    return {layer::fps.get(layer), layer::speed.get(layer), (layer::attributes.get(layer) & layer::frozen) != 0,
        layer::accumulator.get(layer)};
}

int __cdecl hooked_advance(std::uintptr_t layer, float dt)
{
    if (layer == 0) {
        return g_advance_hook.ccall<int>(layer, dt);
    }
    g_layer_by_id[layer::id.get(layer)] = layer;
    const afp_frame_passes::PassAdvance pass
        = g_frame_passes.plan({.layer = layer, .timing = timing(layer), .dt = dt, .update = frame_loop::updates()});
    layer::accumulator.set(layer, pass.accumulator);
    afp_timeline::LayerTracks& tracks = g_layers[layer].timeline;
    tracks.begin_advance(samples(layer));
    afp_timeline::LayerTracks* outer = g_advancing;
    g_advancing = &tracks;
    const int result = g_advance_hook.ccall<int>(layer, pass.dt);
    g_frame_passes.advanced(layer, layer::accumulator.get(layer));
    g_advancing = outer;
    const int steps = afp_timeline::frame_steps(timing(layer), pass.dt, pass.accumulator);
    tracks.end_advance(steps, samples(layer));
    if (steps != 0) {
        g_layers[layer].stepped_by_game = false;
    }
    return result;
}

std::optional<afp_pose::Pose> object_target(const LayerState& state, std::uintptr_t obj, float alpha)
{
    return state.timeline.draw_pose(obj, read_pose(obj), alpha);
}

std::uintptr_t color_block(const afp_pose::ColorTransform& color)
{
    g_color_blocks.push_back(color);
    return address_of(g_color_blocks.back().data());
}

std::vector<Swapped> objects_to_swap(std::uintptr_t layer)
{
    const LayerState& state = g_layers[layer];
    const float alpha = state.stepped_by_game ? state.step_alpha : afp_timeline::alpha(timing(layer));
    std::vector<Swapped> swapped;
    for_each_layer_object(layer, [&](std::uintptr_t obj) {
        if (auto target = object_target(state, obj, alpha)) {
            const std::uintptr_t camera = object::camera.get(obj);
            swapped.push_back(
                {obj, read_pose(obj), *target, object::color.get(obj), camera != 0 ? camera::fov.get(camera) : 0.0f});
        }
    });
    return swapped;
}

void show_targets(const std::vector<Swapped>& swapped)
{
    g_color_blocks.clear();
    g_color_blocks.reserve(swapped.size() + 1);
    for (const Swapped& entry : swapped) {
        write_geometry(entry.obj, entry.target);
        if (entry.target.has_color) {
            object::color.set(entry.obj, color_block(entry.target.color));
        }
        if (entry.target.has_camera) {
            camera::fov.set(object::camera.get(entry.obj), afp_pose::camera_fov(entry.target.camera));
        }
    }
}

void restore_live(const std::vector<Swapped>& swapped)
{
    for (const Swapped& entry : swapped) {
        write_geometry(entry.obj, entry.live);
        object::color.set(entry.obj, entry.color_pointer);
        if (entry.live.has_camera) {
            camera::fov.set(object::camera.get(entry.obj), entry.fov);
        }
    }
}

int __cdecl hooked_draw(std::uintptr_t layer)
{
    if (layer == 0) {
        return g_draw_hook.ccall<int>(layer);
    }
    const std::vector<Swapped> swapped = objects_to_swap(layer);
    show_targets(swapped);
    const int result = g_draw_hook.ccall<int>(layer);
    restore_live(swapped);
    return result;
}

std::uintptr_t first_stack_argument(const safetyhook::Context& ctx)
{
    return read<std::uintptr_t>(ctx.esp + 4);
}

void on_layer_clear(safetyhook::Context& ctx)
{
    const std::uintptr_t layer = first_stack_argument(ctx);
    g_layers.erase(layer);
    std::erase_if(g_layer_by_id, [layer](const auto& entry) { return entry.second == layer; });
}

int __cdecl hooked_init(std::uintptr_t obj)
{
    for (auto& [layer, state] : g_layers) {
        state.timeline.forget(obj);
    }
    return g_init_hook.ccall<int>(obj);
}

void open_game_step(std::uintptr_t clip, const GameStep& step)
{
    const auto found = g_layer_by_id.find(object::layer_id.get(clip));
    if (found == g_layer_by_id.end()) {
        return;
    }
    LayerState& state = g_layers[found->second];
    state.timeline.begin_advance(samples(found->second));
    g_open_step = OpenStep{clip, found->second, object::frame.get(clip), step};
    g_advancing = &state.timeline;
}

int __cdecl hooked_goto(std::uintptr_t clip, int frame)
{
    if (g_advancing != nullptr) {
        g_advancing->mark_goto(clip, object::frame.get(clip), static_cast<std::uint16_t>(frame));
    } else if (g_armed_step) {
        const GameStep step = *g_armed_step;
        g_armed_step.reset();
        open_game_step(clip, step);
    }
    return g_goto_hook.ccall<int>(clip, frame);
}

int __cdecl hooked_set_frame(std::uintptr_t clip, int frame)
{
    if (g_advancing != nullptr) {
        g_advancing->mark_jumped(clip);
    }
    return g_set_frame_hook.ccall<int>(clip, frame);
}

template <typename Fn> safetyhook::InlineHook detour(std::uintptr_t libafp, const CodeSite& site, Fn* destination)
{
    return game::inline_hook_address(site.address(libafp), destination);
}
}

bool install(HMODULE libafp_module)
{
    const std::uintptr_t libafp = game::module_base(libafp_module);
    for (const CodeSite* site : {&code::layer_advance, &code::layer_draw_frame, &code::object_init,
             &code::clip_goto_frame, &code::clip_set_frame_direct, &code::layer_clear}) {
        if (!site->matches(libafp)) {
            return false;
        }
    }
    g_init_hook = detour(libafp, code::object_init, &hooked_init);
    g_goto_hook = detour(libafp, code::clip_goto_frame, &hooked_goto);
    g_set_frame_hook = detour(libafp, code::clip_set_frame_direct, &hooked_set_frame);
    g_advance_hook = detour(libafp, code::layer_advance, &hooked_advance);
    g_draw_hook = detour(libafp, code::layer_draw_frame, &hooked_draw);
    g_layer_clear_hook = game::mid_hook_address(code::layer_clear.address(libafp), on_layer_clear);
    return true;
}

void expect_game_step(const GameStep& step)
{
    g_armed_step = step;
}

namespace {

int frame_steps_between(int from, int to)
{
    if (to == from) {
        return 0;
    }
    return to == from + 1 ? 1 : -1;
}

}

void finish_game_step()
{
    g_armed_step.reset();
    if (!g_open_step) {
        return;
    }
    const OpenStep open = *g_open_step;
    g_open_step.reset();
    g_advancing = nullptr;
    LayerState& state = g_layers[open.layer];
    const int to = object::frame.get(open.clip);
    state.timeline.end_advance(frame_steps_between(open.from, to), samples(open.layer));
    state.stepped_by_game = true;
    state.step_alpha = open.step.alpha;
}

}
