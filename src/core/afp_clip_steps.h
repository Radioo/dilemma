#pragma once

#include "core/afp_frame_tags.h"

#include <cstdint>
#include <optional>
#include <set>
#include <unordered_map>
#include <utility>

namespace dilemma::afp_clip_steps {

struct LayerTiming {
    float fps = 0.0f;
    float speed = 1.0f;
    float accumulator = 0.0f;
    bool advances = true;
};

[[nodiscard]] int next_frame_steps(const LayerTiming& now, float dt);

struct ClipState {
    std::uintptr_t clip = 0;
    std::uintptr_t tags = 0;
    int frame = 0;
    bool stopped = false;
    bool moved_by_game = false;
};

class ClipSteps {
public:
    void start_update(std::uint64_t update);
    void forget(std::uintptr_t clip);
    [[nodiscard]] std::optional<afp_frame_tags::Step> next(const ClipState& now, int steps);

private:
    struct Expected {
        afp_frame_tags::Step step;
        bool scripted = false;
        int misses = 0;
        std::uint64_t update = 0;
    };

    [[nodiscard]] int settle(const ClipState& now);
    [[nodiscard]] bool stepped_before(const afp_frame_tags::Step& step) const;

    std::unordered_map<std::uintptr_t, Expected> m_expected;
    std::set<std::pair<std::uintptr_t, int>> m_stepped_scripts;
    std::uint64_t m_update = 0;
};

}
