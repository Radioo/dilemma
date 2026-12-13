#include "core/afp_timeline.h"

#include <algorithm>
#include <cmath>
#include <utility>

namespace dilemma::afp_timeline {

namespace {

constexpr float whole_alpha = 1.0f;

}

int frame_steps(const LayerTiming& after, float dt, float accumulator_before)
{
    if (!(after.fps > 0.0f)) {
        return -1;
    }
    const float advanced = after.frozen ? 0.0f : std::fabs(after.speed * dt);
    return static_cast<int>(std::lround((accumulator_before + advanced - after.accumulator) * after.fps));
}

float alpha(const LayerTiming& now)
{
    if (!(now.fps > 0.0f)) {
        return whole_alpha;
    }
    return std::clamp(now.accumulator * now.fps, 0.0f, whole_alpha);
}

void LayerTracks::begin_advance(std::span<const Sample> before)
{
    m_before.clear();
    m_jumped.clear();
    for (const Sample& sample : before) {
        m_before.emplace(sample.object, sample.pose);
    }
    m_in_advance = true;
}

void LayerTracks::mark_jumped(std::uintptr_t clip)
{
    if (m_in_advance) {
        m_jumped.insert(clip);
    }
}

void LayerTracks::mark_goto(std::uintptr_t clip, std::uint16_t from_frame, std::uint16_t to_frame)
{
    if (static_cast<int>(to_frame) != static_cast<int>(from_frame) + 1) {
        mark_jumped(clip);
    }
}

void LayerTracks::forget(std::uintptr_t object)
{
    m_tracks.erase(object);
    m_before.erase(object);
}

void LayerTracks::end_advance(int steps, std::span<const Sample> after)
{
    std::unordered_map<std::uintptr_t, Track> next;
    next.reserve(after.size());
    for (const Sample& sample : after) {
        const bool parent_jumped = m_jumped.contains(sample.parent);
        const auto before = m_before.find(sample.object);
        const auto kept = m_tracks.find(sample.object);
        const bool stable = !sample.script_controlled && !parent_jumped;
        if (steps == 1 && stable && before != m_before.end() && afp_pose::interpolable(before->second, sample.pose)) {
            next.emplace(sample.object, Track{.from = before->second, .to = sample.pose});
        } else if (steps == 0 && stable && kept != m_tracks.end() && kept->second.to == sample.pose) {
            next.emplace(sample.object, kept->second);
        } else {
            next.emplace(sample.object, Track{.from = sample.pose, .to = sample.pose});
        }
    }
    m_tracks = std::move(next);
    m_before.clear();
    m_jumped.clear();
    m_in_advance = false;
}

std::optional<afp_pose::Pose> LayerTracks::draw_pose(
    std::uintptr_t object, const afp_pose::Pose& live, float alpha) const
{
    const auto found = m_tracks.find(object);
    if (found == m_tracks.end()) {
        return std::nullopt;
    }
    const Track& track = found->second;
    if (track.from == track.to || !(live == track.to)) {
        return std::nullopt;
    }
    return afp_pose::lerp(track.from, track.to, alpha);
}

}
