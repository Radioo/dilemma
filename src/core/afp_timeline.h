#pragma once

#include "core/afp_pose.h"

#include <cstdint>
#include <optional>
#include <span>
#include <unordered_map>
#include <unordered_set>

namespace dilemma::afp_timeline {

struct LayerTiming {
    float fps = 0.0f;
    float speed = 1.0f;
    bool frozen = false;
    float accumulator = 0.0f;
};

[[nodiscard]] int frame_steps(const LayerTiming& after, float dt, float accumulator_before);
[[nodiscard]] float alpha(const LayerTiming& now);

struct Sample {
    std::uintptr_t object = 0;
    std::uintptr_t parent = 0;
    bool script_controlled = false;
    afp_pose::Pose pose;
};

class LayerTracks {
public:
    void begin_advance(std::span<const Sample> before);
    void mark_jumped(std::uintptr_t clip);
    void mark_goto(std::uintptr_t clip, std::uint16_t from_frame, std::uint16_t to_frame);
    void forget(std::uintptr_t object);
    void end_advance(int steps, std::span<const Sample> after);

    [[nodiscard]] std::optional<afp_pose::Pose> draw_pose(
        std::uintptr_t object, const afp_pose::Pose& live, float alpha) const;

private:
    struct Track {
        afp_pose::Pose from;
        afp_pose::Pose to;
    };

    std::unordered_map<std::uintptr_t, Track> m_tracks;
    std::unordered_map<std::uintptr_t, afp_pose::Pose> m_before;
    std::unordered_set<std::uintptr_t> m_jumped;
    bool m_in_advance = false;
};

}
