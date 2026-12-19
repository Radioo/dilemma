#include "features/afp_layer_interp.h"

#include "features/afp_frame_writes.h"
#include "features/afp_halfway.h"
#include "features/afp_layer_layout.h"
#include "features/afp_pose_reads.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <cstdint>
#include <optional>
#include <vector>

namespace dilemma::afp_layer_interp {

namespace {

using namespace afp_layer_layout;

struct Swapped {
    std::uintptr_t obj;
    object::PoseBlock saved;
    std::uint32_t placed_fields;
};

std::optional<afp_halfway::HalfwayPoses> g_poses;
std::vector<Swapped> g_swapped;
safetyhook::InlineHook g_draw_hook;
safetyhook::InlineHook g_create_hook;
UpdateCount g_updates = nullptr;

afp_pose::Pose read_pose(std::uintptr_t obj)
{
    afp_pose::Pose pose;
    pose.depth = object::depth.get(obj);
    pose.has_matrix3d = true;
    pose.only_matrix3d = true;
    pose.matrix3d = object::matrix_identity.get(obj) != 0 ? afp_pose::identity_matrix : object::matrix.get(obj);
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

WrittenColors::Choice written_color(std::uintptr_t obj, PoseUse use)
{
    return afp_frame_writes::color_of(object::id.get(obj), use);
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

void show_objects(const std::vector<afp_halfway::ObjectTarget>& targets)
{
    g_swapped.clear();
    for (const afp_halfway::ObjectTarget& target : targets) {
        g_swapped.push_back(
            {target.object, object::pose_block.get(target.object), object::placed_fields.get(target.object)});
        write_target(target.object, target.pose);
    }
}

void restore_objects()
{
    for (const Swapped& entry : g_swapped) {
        restore_live(entry);
    }
}

constexpr afp_halfway::Build build{
    .object{.flags = object::flags,
        .timeline = object::placed_fields,
        .frame = object::frame,
        .stream = object::stream,
        .character = object::character,
        .camera = object::camera,
        .first_child = object::first_child,
        .next = object::next},
    .layer{.attributes = layer::attributes,
        .flags = layer::flags,
        .speed = layer::speed,
        .fps = layer::fps,
        .accumulator = layer::accumulator,
        .root_clip = layer::root_clip},
    .tags{.stream_data = code::stream_data,
        .character_id = code::tag_character_id,
        .sprite_tags = tags::of_sprite,
        .stream_tags = tags::of_stream},
    .read_pose = read_pose,
    .written_color = written_color,
    .show_objects = show_objects,
    .restore_objects = restore_objects,
};

int __cdecl hooked_draw(std::uintptr_t layer)
{
    afp_halfway::HalfwayPoses& poses = *g_poses;
    const bool shown = poses.show(layer, g_updates(), PoseUse::shown_on_screen);
    const int result = register_calls::eax_of_eax_call(g_draw_hook.trampoline().address(), layer);
    if (shown) {
        poses.restore();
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
    afp_halfway::HalfwayPoses& poses = *g_poses;
    poses.object_created(obj);
    return obj;
}

}

void frame_advanced(float dt)
{
    if (g_poses) {
        g_poses->frame_advanced(dt);
    }
}

bool install(HMODULE libafp_module, UpdateCount updates)
{
    const std::uintptr_t libafp = game::module_base(libafp_module);
    const afp_halfway::HalfwayPoses poses(build, libafp);
    if (!poses.build_matches() || !code::layer_draw.matches(libafp) || !code::object_create.matches(libafp)) {
        return false;
    }
    g_poses = poses;
    g_updates = updates;
    g_create_hook = game::inline_hook_address(code::object_create.address(libafp), &hooked_create);
    g_draw_hook = game::inline_hook_address(code::layer_draw.address(libafp), &draw_thunk);
    return static_cast<bool>(g_create_hook) && static_cast<bool>(g_draw_hook)
        && afp_pose_reads::install(libafp, code::pose_query, *g_poses, updates);
}

}
