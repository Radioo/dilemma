#include "features/afp_halfway.h"

#include "core/units.h"
#include "features/machine_handover.h"

#include <algorithm>
#include <cstddef>
#include <optional>

namespace dilemma::afp_halfway {

namespace {

using CharacterId = std::uint32_t(__cdecl*)(std::uintptr_t character);

constexpr std::uint32_t no_character = 0xFFFF;

namespace layer_attribute {
constexpr std::uint32_t frozen = 0x40;
constexpr std::uint32_t stops_at_end = 0x200;
}

namespace layer_flag {
constexpr std::uint32_t not_advanced = 0x8;
}

namespace object_flag {
constexpr std::uint32_t script_created = 0x2;
constexpr std::uint32_t dead = 0x4;
constexpr std::uint32_t stopped_or_new = 0x2000081;
constexpr std::uint32_t script_controlled = 0x40000;
constexpr std::uint32_t stream_root = 0x1000000;
constexpr std::uint32_t direct_image = 0x10000000;
}

namespace timeline_flag {
constexpr std::uint32_t stops_at_end = 0x1;
constexpr std::uint32_t position_locked = 0x4;
constexpr std::uint32_t scale_or_rotation_locked = 0x18;
}

namespace sprite {
constexpr Field<std::uintptr_t> data{2 * sizeof(std::uintptr_t)};
}

namespace camera {
constexpr Field<std::uint16_t> id{0x02};
constexpr Field<float> fov{0x04};
constexpr Field<afp_pose::Camera> fields{0x08};
constexpr Field<std::uintptr_t> next{0x20};
}

void swap_cameras(std::vector<CameraTarget>& cameras)
{
    for (CameraTarget& target : cameras) {
        const CameraTarget saved{target.camera, camera::fields.get(target.camera), camera::fov.get(target.camera)};
        camera::fields.set(target.camera, target.fields);
        camera::fov.set(target.camera, target.fov);
        target = saved;
    }
}

afp_pose::Pose held_color(const afp_pose::Pose& from, const afp_pose::Pose& next, bool opacity_follows)
{
    constexpr std::size_t opacity = 3;
    afp_pose::Pose held = next;
    held.has_color = from.has_color;
    held.color = from.color;
    if (opacity_follows && from.has_color) {
        held.color[opacity] = next.has_color ? next.color[opacity] : afp_pose::identity_color[opacity];
    }
    return held;
}

afp_pose::Pose halfway_pose(
    const WrittenColors::Choice& written, const afp_pose::Pose& live, const afp_pose::Pose& next)
{
    afp_pose::Pose from = live;
    if (written.from) {
        from.has_color = written.from->has_value();
        from.color = written.from->value_or(afp_pose::ColorTransform{});
    }
    const afp_pose::Pose to = written.held ? held_color(from, next, written.opacity_follows) : next;
    return to == from ? from : afp_pose::lerp(from, to, units::half);
}

}

HalfwayPoses::HalfwayPoses(const Build& build, std::uintptr_t libafp) : m_build(build), m_libafp(libafp)
{
}

bool HalfwayPoses::build_matches() const
{
    return m_build.tags.character_id.matches(m_libafp);
}

void HalfwayPoses::frame_advanced(float dt)
{
    m_frame_dt = dt;
}

void HalfwayPoses::object_created(std::uintptr_t object)
{
    m_clips.forget(object);
}

void HalfwayPoses::layer_moved_by_game(std::uintptr_t root_clip, int steps, std::uint64_t update)
{
    m_game_move = {.root_clip = root_clip, .steps = steps, .update = update};
}

int HalfwayPoses::layer_steps(std::uintptr_t layer) const
{
    const LayerLayout& fields = m_build.layer;
    const bool advances = (fields.attributes.get(layer) & layer_attribute::frozen) == 0
        && (fields.flags.get(layer) & layer_flag::not_advanced) == 0;
    return afp_clip_steps::next_frame_steps({.fps = fields.fps.get(layer),
                                                .speed = fields.speed.get(layer),
                                                .accumulator = fields.accumulator.get(layer),
                                                .advances = advances},
        m_frame_dt);
}

bool HalfwayPoses::show(std::uintptr_t layer, std::uint64_t update, PoseUse use, Reach reach)
{
    if (m_shown || layer == 0 || machine_handover::frame_start(update)) {
        return false;
    }
    m_use = use;
    m_with_children = reach.with_children;
    find_path(reach.clip);
    find_targets(layer, update);
    m_build.show_objects(m_targets.objects);
    swap_cameras(m_targets.cameras);
    m_shown = true;
    return true;
}

void HalfwayPoses::restore()
{
    swap_cameras(m_targets.cameras);
    m_build.restore_objects();
    m_shown = false;
}

void HalfwayPoses::find_path(std::uintptr_t clip)
{
    m_path.clear();
    for (std::uintptr_t at = clip; at != 0; at = m_build.object.parent.get(at)) {
        m_path.push_back(at);
    }
    std::ranges::reverse(m_path);
}

void HalfwayPoses::find_targets(std::uintptr_t layer, std::uint64_t update)
{
    m_targets.objects.clear();
    m_targets.cameras.clear();
    const std::uintptr_t first_root = m_build.layer.root_clip.get(layer);
    m_clips.start_update(update);
    m_moved_by_game = first_root != 0 && m_game_move.root_clip == first_root && m_game_move.update == update;
    m_steps = m_moved_by_game ? m_game_move.steps : layer_steps(layer);
    bool layer_stops = (m_build.layer.attributes.get(layer) & layer_attribute::stops_at_end) != 0;
    for (std::uintptr_t root = first_root; root != 0; root = m_build.object.next.get(root)) {
        const bool wanted = m_path.empty() || m_path.front() == root;
        if (wanted && (m_build.object.flags.get(root) & object_flag::dead) == 0) {
            visit(root, false, layer_stops, Path{m_path}.subspan(m_path.empty() ? 0 : 1));
        }
        layer_stops = false;
    }
}

std::uintptr_t HalfwayPoses::tags_of(std::uintptr_t clip) const
{
    if ((m_build.object.flags.get(clip) & object_flag::stream_root) != 0) {
        return m_build.tags.of_stream(clip);
    }
    const std::uintptr_t character = m_build.object.character.get(clip);
    if (character == 0 || afp_frame_tags::tag_type(character) != afp_frame_tags::sprite_tag) {
        return 0;
    }
    return sprite::data.get(character) + m_build.tags.sprite_tags;
}

bool HalfwayPoses::holds_at_end(std::uintptr_t clip, std::uintptr_t tags, bool layer_stops) const
{
    if (!layer_stops && (m_build.object.timeline.get(clip) & timeline_flag::stops_at_end) == 0) {
        return false;
    }
    return tags == 0 || m_build.object.frame.get(clip) + 1 >= afp_frame_tags::frame_count(tags);
}

void HalfwayPoses::visit(std::uintptr_t clip, bool held, bool layer_stops, Path below)
{
    const ObjectLayout& fields = m_build.object;
    const std::uintptr_t tags = tags_of(clip);
    const bool held_here = held || holds_at_end(clip, tags, layer_stops);
    const bool stopped = (fields.flags.get(clip) & object_flag::stopped_or_new) != 0;
    const auto step = m_clips.next({.clip = clip,
                                       .tags = tags,
                                       .frame = fields.frame.get(clip),
                                       .stopped = stopped || held_here,
                                       .moved_by_game = m_moved_by_game},
        m_steps);
    if (step) {
        add_cameras(clip, *step);
    }
    visit_children(clip, step, held_here, below);
}

void HalfwayPoses::visit_children(
    std::uintptr_t clip, const std::optional<afp_frame_tags::Step>& step, bool held, Path below)
{
    if (!below.empty()) {
        visit_child(below.front(), step, held, below.subspan(1));
        return;
    }
    if (!m_with_children) {
        return;
    }
    const ObjectLayout& fields = m_build.object;
    for (std::uintptr_t child = fields.first_child.get(clip); child != 0; child = fields.next.get(child)) {
        visit_child(child, step, held, below);
    }
}

void HalfwayPoses::visit_child(
    std::uintptr_t child, const std::optional<afp_frame_tags::Step>& step, bool held, Path below)
{
    if ((m_build.object.flags.get(child) & object_flag::dead) != 0) {
        return;
    }
    if (step) {
        add_object(child, *step);
    }
    visit(child, held, false, below);
}

void HalfwayPoses::add_object(std::uintptr_t object, const afp_frame_tags::Step& step)
{
    const std::uint32_t flags = m_build.object.flags.get(object);
    const std::uint32_t timeline = m_build.object.timeline.get(object);
    if ((flags & object_flag::script_controlled) != 0 || (timeline & timeline_flag::scale_or_rotation_locked) != 0) {
        return;
    }
    const std::uintptr_t character = m_build.object.character.get(object);
    const auto character_id = function_at<CharacterId>(m_build.tags.character_id.address(m_libafp));
    const afp_frame_tags::PlacedObject placed{
        .character = character != 0 ? character_id(character) : no_character,
        .sprite = character != 0 && afp_frame_tags::tag_type(character) == afp_frame_tags::sprite_tag,
        .script_created = (flags & object_flag::script_created) != 0,
        .direct_image = (flags & object_flag::direct_image) != 0,
        .position_locked = (timeline & timeline_flag::position_locked) != 0,
    };
    const afp_pose::Pose now = m_build.read_pose(object);
    const std::optional<afp_frame_tags::NextPose> next = afp_frame_tags::pose_after(step, placed, now);
    if (!next) {
        return;
    }
    const WrittenColors::Choice written = m_build.written_color(object, m_use);
    if (!next->placed && !written.from) {
        return;
    }
    const afp_pose::Pose halfway = halfway_pose(written, now, next->pose);
    if (halfway != now) {
        m_targets.objects.push_back({object, halfway});
    }
}

void HalfwayPoses::add_cameras(std::uintptr_t clip, const afp_frame_tags::Step& step)
{
    for (std::uintptr_t at = m_build.object.camera.get(clip); at != 0; at = camera::next.get(at)) {
        const afp_pose::Camera now = camera::fields.get(at);
        const afp_pose::Camera next = afp_frame_tags::camera_after(step, camera::id.get(at), now);
        if (next != now) {
            const afp_pose::Camera halfway = afp_pose::lerp(now, next, units::half);
            m_targets.cameras.push_back({at, halfway, afp_pose::camera_fov(halfway)});
        }
    }
}

}
