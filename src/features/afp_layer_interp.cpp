#include "features/afp_layer_interp.h"

#include "features/afp_frame_writes.h"
#include "features/afp_halfway.h"
#include "features/afp_layer_builds.h"
#include "features/afp_layer_hooks.h"
#include "features/afp_layer_layout.h"
#include "features/afp_pose_reads.h"
#include "hook/game_module.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace dilemma::afp_layer_interp {

namespace {

using namespace afp_layer_layout;
using afp_layer_builds::LayerBuild;

struct Swapped {
    std::uintptr_t obj;
    object::PoseBlock saved;
    std::uint32_t placed_fields;
};

std::optional<afp_halfway::HalfwayPoses> g_poses;
std::vector<Swapped> g_swapped;
const LayerBuild* g_layers = nullptr;
std::uintptr_t g_libafp = 0;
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

#ifdef _M_X64
std::uintptr_t stream_data(std::uintptr_t root_clip)
{
    return object::stream.get(root_clip);
}

bool stream_data_matches()
{
    return true;
}
#else
std::uintptr_t stream_data(std::uintptr_t root_clip)
{
    using StreamData = std::uintptr_t(__cdecl*)(std::uint32_t stream, const char* caller);
    return function_at<StreamData>(g_layers->stream_data.address(g_libafp))(object::stream.get(root_clip), "dilemma");
}

bool stream_data_matches()
{
    return g_layers->stream_data.matches(g_libafp);
}
#endif

std::uintptr_t stream_tags(std::uintptr_t root_clip)
{
    const std::uintptr_t data = stream_data(root_clip);
    return data != 0 ? data + tags::of_stream : 0;
}

afp_halfway::Build halfway_build()
{
    return {.object{.flags = object::flags,
                .timeline = object::placed_fields,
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
        .tags{.character_id = g_layers->tag_character_id, .sprite_tags = tags::of_sprite, .of_stream = stream_tags},
        .read_pose = read_pose,
        .written_color = written_color,
        .show_objects = show_objects,
        .restore_objects = restore_objects};
}

void object_created(std::uintptr_t object)
{
    if (g_poses) {
        g_poses->object_created(object);
    }
}

bool before_draw(std::uintptr_t layer)
{
    return g_poses && g_poses->show(layer, g_updates(), PoseUse::shown_on_screen);
}

void after_draw()
{
    if (g_poses) {
        g_poses->restore();
    }
}

constexpr afp_layer_hooks::Callbacks callbacks{
    .object_created = object_created, .before_draw = before_draw, .after_draw = after_draw};

}

void frame_advanced(float dt)
{
    if (g_poses) {
        g_poses->frame_advanced(dt);
    }
}

bool install(HMODULE libafp_module, UpdateCount updates)
{
    g_libafp = game::module_base(libafp_module);
    g_layers = afp_layer_builds::build_of(g_libafp);
    if (g_layers == nullptr || !stream_data_matches()) {
        return false;
    }
    const afp_halfway::HalfwayPoses poses(halfway_build(), g_libafp);
    if (!poses.build_matches()) {
        return false;
    }
    g_poses = poses;
    g_updates = updates;
    return afp_layer_hooks::install(g_libafp, *g_layers, callbacks)
        && afp_pose_reads::install(g_libafp, g_layers->pose_query, *g_poses, updates);
}

}
