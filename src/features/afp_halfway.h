#pragma once

#include "core/afp_clip_steps.h"
#include "core/afp_frame_tags.h"
#include "core/afp_pose.h"
#include "core/memory.h"
#include "core/written_colors.h"

#include <cstdint>
#include <optional>
#include <vector>

namespace dilemma::afp_halfway {

struct ObjectLayout {
    Field<std::uint32_t> flags;
    Field<std::uint32_t> timeline;
    Field<std::uint16_t> frame;
    Field<std::uint32_t> stream;
    Field<std::uintptr_t> character;
    Field<std::uintptr_t> camera;
    Field<std::uintptr_t> first_child;
    Field<std::uintptr_t> next;
};

struct LayerLayout {
    Field<std::uint32_t> attributes;
    Field<std::uint32_t> flags;
    Field<float> speed;
    Field<float> fps;
    Field<float> accumulator;
    Field<std::uintptr_t> root_clip;
};

struct TagLayout {
    CodeSite stream_data;
    CodeSite character_id;
    std::uintptr_t sprite_tags;
    std::uintptr_t stream_tags;
};

struct ObjectTarget {
    std::uintptr_t object = 0;
    afp_pose::Pose pose;
};

struct CameraTarget {
    std::uintptr_t camera = 0;
    afp_pose::Camera fields{};
    float fov = 0.0f;
};

struct Targets {
    std::vector<ObjectTarget> objects;
    std::vector<CameraTarget> cameras;
};

struct Build {
    ObjectLayout object;
    LayerLayout layer;
    TagLayout tags;
    afp_pose::Pose (*read_pose)(std::uintptr_t object);
    WrittenColors::Choice (*written_color)(std::uintptr_t object, PoseUse use);
    void (*show_objects)(const std::vector<ObjectTarget>& targets);
    void (*restore_objects)();
};

class HalfwayPoses {
public:
    HalfwayPoses(const Build& build, std::uintptr_t libafp);

    [[nodiscard]] bool build_matches() const;
    void frame_advanced(float dt);
    void object_created(std::uintptr_t object);
    void layer_moved_by_game(std::uintptr_t root_clip, int steps, std::uint64_t update);
    [[nodiscard]] bool show(std::uintptr_t layer, std::uint64_t update, PoseUse use);
    void restore();

private:
    struct GameMove {
        std::uintptr_t root_clip = 0;
        int steps = 0;
        std::uint64_t update = 0;
    };

    [[nodiscard]] Targets targets(std::uintptr_t layer, std::uint64_t update);
    [[nodiscard]] afp_pose::Pose halfway_pose(
        std::uintptr_t object, const afp_pose::Pose& live, const afp_pose::Pose& next) const;
    [[nodiscard]] int layer_steps(std::uintptr_t layer) const;
    [[nodiscard]] std::uintptr_t tags_of(std::uintptr_t clip) const;
    [[nodiscard]] bool holds_at_end(std::uintptr_t clip, std::uintptr_t tags, bool layer_stops) const;
    void visit(std::uintptr_t clip, bool held, bool layer_stops);
    void add_object(std::uintptr_t object, const afp_frame_tags::Step& step);
    void add_cameras(std::uintptr_t clip, const afp_frame_tags::Step& step);

    Build m_build;
    std::uintptr_t m_libafp;
    afp_clip_steps::ClipSteps m_clips;
    float m_frame_dt = 0.0f;
    GameMove m_game_move;
    bool m_moved_by_game = false;
    int m_steps = 0;
    Targets m_targets;
    bool m_shown = false;
    PoseUse m_use = PoseUse::shown_on_screen;
    std::vector<CameraTarget> m_live_cameras;
};

}
