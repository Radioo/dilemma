#include "games/booth/afp_interp.h"

#include "core/afp_clip_params.h"
#include "core/written_colors.h"
#include "features/afp_halfway.h"
#include "features/afp_pose_reads.h"
#include "games/booth/afp_layout.h"
#include "games/booth/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace dilemma::booth::afp_interp {

namespace {

using namespace afp_layout;

struct Swapped {
    std::uintptr_t obj;
    afp_pose::Pose live;
    std::uintptr_t color_pointer;
};

std::optional<afp_halfway::HalfwayPoses> g_poses;
std::vector<Swapped> g_swapped;
std::vector<afp_pose::ColorTransform> g_color_blocks;
WrittenColors g_written_colors;
safetyhook::InlineHook g_draw_hook;
safetyhook::InlineHook g_init_hook;
safetyhook::MidHook g_clip_write_hook;

constexpr std::uintptr_t written_mode_on_stack = 0x20;

using StreamData = std::uintptr_t(__cdecl*)(std::uint32_t stream, const char* caller);

StreamData g_stream_data = nullptr;

afp_pose::Pose read_pose(std::uintptr_t obj)
{
    afp_pose::Pose pose;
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
    return pose;
}

void write_geometry(std::uintptr_t obj, const afp_pose::Pose& pose)
{
    object::matrix.set(obj, pose.matrix);
    object::anchor.set(obj, pose.anchor);
    if (pose.has_matrix3d) {
        write(object::matrix3d.get(obj), pose.matrix3d);
    }
}

std::uintptr_t color_block(const afp_pose::ColorTransform& color)
{
    g_color_blocks.push_back(color);
    return address_of(g_color_blocks.back().data());
}

void on_clip_write(safetyhook::Context& ctx)
{
    if (afp_clip_params::writes_color(read<std::uint32_t>(ctx.esp + written_mode_on_stack))) {
        g_written_colors.written(ctx.edi, std::nullopt);
    }
}

WrittenColors::Choice written_color(std::uintptr_t obj, PoseUse use)
{
    return g_written_colors.choose(obj, use);
}

void show_objects(const std::vector<afp_halfway::ObjectTarget>& targets)
{
    g_swapped.clear();
    g_color_blocks.clear();
    g_color_blocks.reserve(targets.size());
    for (const afp_halfway::ObjectTarget& target : targets) {
        g_swapped.push_back({target.object, read_pose(target.object), object::color.get(target.object)});
        write_geometry(target.object, target.pose);
        if (target.pose.has_color) {
            object::color.set(target.object, color_block(target.pose.color));
        }
    }
}

void restore_objects()
{
    for (const Swapped& entry : g_swapped) {
        write_geometry(entry.obj, entry.live);
        object::color.set(entry.obj, entry.color_pointer);
    }
}

std::uintptr_t stream_tags(std::uintptr_t root_clip)
{
    const std::uintptr_t data = g_stream_data(object::stream.get(root_clip), "dilemma");
    return data != 0 ? data + tags::of_stream : 0;
}

constexpr afp_halfway::Build build{
    .object{.flags = object::flags,
        .timeline = object::timeline,
        .frame = object::frame,
        .character = object::character,
        .camera = object::camera,
        .parent = object::parent,
        .first_child = object::first_child,
        .next = object::next},
    .layer{.attributes = layer::attributes,
        .flags = layer::flags,
        .speed = layer::speed,
        .fps = layer::fps,
        .accumulator = layer::accumulator,
        .root_clip = layer::root_clip},
    .tags{.character_id = code::tag_character_id, .sprite_tags = tags::of_sprite, .of_stream = stream_tags},
    .read_pose = read_pose,
    .written_color = written_color,
    .show_objects = show_objects,
    .restore_objects = restore_objects,
};

int __cdecl hooked_draw(std::uintptr_t layer)
{
    afp_halfway::HalfwayPoses& poses = *g_poses;
    const bool shown = poses.show(layer, frame_loop::updates(), PoseUse::shown_on_screen);
    const int result = g_draw_hook.ccall<int>(layer);
    if (shown) {
        poses.restore();
    }
    return result;
}

int __cdecl hooked_init(std::uintptr_t obj)
{
    afp_halfway::HalfwayPoses& poses = *g_poses;
    poses.object_created(obj);
    return g_init_hook.ccall<int>(obj);
}

}

bool install(HMODULE libafp_module)
{
    const std::uintptr_t libafp = game::module_base(libafp_module);
    const afp_halfway::HalfwayPoses poses(build, libafp);
    if (!poses.build_matches() || !code::layer_draw_frame.matches(libafp) || !code::object_init.matches(libafp)
        || !code::clip_write.matches(libafp) || !code::stream_data.matches(libafp)) {
        return false;
    }
    g_stream_data = function_at<StreamData>(code::stream_data.address(libafp));
    g_poses = poses;
    g_init_hook = game::inline_hook_address(code::object_init.address(libafp), &hooked_init);
    g_draw_hook = game::inline_hook_address(code::layer_draw_frame.address(libafp), &hooked_draw);
    g_clip_write_hook = game::mid_hook_address(code::clip_write.address(libafp), on_clip_write);
    return static_cast<bool>(g_init_hook) && static_cast<bool>(g_draw_hook) && static_cast<bool>(g_clip_write_hook)
        && afp_pose_reads::install(libafp, code::pose_query, *g_poses, frame_loop::updates);
}

void frame_advanced(float dt)
{
    g_written_colors.start_frame();
    if (g_poses) {
        g_poses->frame_advanced(dt);
    }
}

void layer_moved_by_game(std::uintptr_t root_clip, int steps)
{
    if (g_poses) {
        g_poses->layer_moved_by_game(root_clip, steps, frame_loop::updates());
    }
}

}
