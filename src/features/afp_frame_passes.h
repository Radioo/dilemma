#pragma once

#include "core/afp_timeline.h"

#include <cstdint>
#include <unordered_map>

namespace dilemma::afp_frame_passes {

struct LayerAdvance {
    std::uintptr_t layer = 0;
    afp_timeline::LayerTiming timing;
    float dt = 0.0f;
    std::uint64_t update = 0;
};

struct PassAdvance {
    float dt = 0.0f;
    float accumulator = 0.0f;
};

class FramePasses {
public:
    [[nodiscard]] PassAdvance plan(const LayerAdvance& advance);
    void advanced(std::uintptr_t layer, float accumulator);

private:
    struct HalfStep {
        float dt = 0.0f;
        float before = 0.0f;
        float after = 0.0f;
    };

    [[nodiscard]] PassAdvance plan_before_frame_start(const LayerAdvance& advance);
    [[nodiscard]] PassAdvance plan_frame_start(const LayerAdvance& advance) const;

    std::unordered_map<std::uintptr_t, HalfStep> m_half_steps;
    std::uint64_t m_half_step_update = 0;
};

}
