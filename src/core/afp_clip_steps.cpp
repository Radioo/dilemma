#include "core/afp_clip_steps.h"

#include <utility>

namespace dilemma::afp_clip_steps {

namespace {

constexpr std::uint64_t updates_per_frame = 2;
constexpr int misses_of_a_driven_clip = 2;

}

int next_frame_steps(const LayerTiming& now, float dt)
{
    if (!now.advances || !(now.fps > 0.0f)) {
        return 0;
    }
    const float step = 1.0f / now.fps;
    const float two_steps = step + step;
    float left = now.speed * dt;
    float accumulator = now.accumulator;
    int steps = 0;
    while (left > 0.0f) {
        const bool last = left <= step || accumulator + left < two_steps;
        const float part = last ? left : step;
        left = last ? 0.0f : left - step;
        accumulator += part;
        if (accumulator >= step) {
            accumulator -= step;
            ++steps;
        }
    }
    return steps;
}

void ClipSteps::start_update(std::uint64_t update)
{
    if (update == m_update) {
        return;
    }
    m_update = update;
    std::erase_if(m_expected, [update](const auto& entry) { return entry.second.update + updates_per_frame < update; });
}

void ClipSteps::forget(std::uintptr_t clip)
{
    m_expected.erase(clip);
}

std::optional<afp_frame_tags::Step> ClipSteps::next(const ClipState& now, int steps)
{
    const auto found = m_expected.find(now.clip);
    const int misses = now.moved_by_game ? 0 : settle(now, found);
    if (now.tags == 0 || now.stopped || steps == 0 || now.frame + steps >= afp_frame_tags::frame_count(now.tags)) {
        if (found != m_expected.end()) {
            m_expected.erase(found);
        }
        return std::nullopt;
    }
    const afp_frame_tags::Step step{.tags = now.tags, .frame = now.frame, .frames = steps};
    if (now.moved_by_game) {
        return step;
    }
    const bool scripted = afp_frame_tags::runs_script(step);
    const Expected expected{.step = step, .scripted = scripted, .misses = misses, .update = m_update};
    if (found != m_expected.end()) {
        found->second = expected;
    } else {
        m_expected.emplace(now.clip, expected);
    }
    if (misses >= misses_of_a_driven_clip || (scripted && !stepped_before(step))) {
        return std::nullopt;
    }
    return step;
}

int ClipSteps::settle(const ClipState& now, Clips::const_iterator found)
{
    if (found == m_expected.end() || found->second.step.tags != now.tags) {
        return 0;
    }
    const Expected& expected = found->second;
    if (expected.update + updates_per_frame != m_update) {
        return expected.update == m_update ? expected.misses : 0;
    }
    const bool stepped = now.frame == expected.step.frame + expected.step.frames;
    if (expected.scripted) {
        const std::pair key{now.tags, expected.step.frame};
        if (stepped) {
            m_stepped_scripts.insert(key);
        } else {
            m_stepped_scripts.erase(key);
        }
        return 0;
    }
    if (stepped) {
        return 0;
    }
    return now.frame == expected.step.frame ? misses_of_a_driven_clip : expected.misses + 1;
}

bool ClipSteps::stepped_before(const afp_frame_tags::Step& step) const
{
    return m_stepped_scripts.contains({step.tags, step.frame});
}

}
