#include "features/afp_frame_passes.h"

#include "features/machine_handover.h"

#include <algorithm>
#include <cmath>

namespace dilemma::afp_frame_passes {

namespace {

constexpr int rounding_steps = 8;

bool moving(const LayerAdvance& advance)
{
    return advance.timing.fps > 0.0f && !advance.timing.frozen && advance.timing.speed != 0.0f && advance.dt > 0.0f;
}

bool reaches_next_frame(const afp_timeline::LayerTiming& timing, float dt)
{
    return std::fabs(dt * timing.speed) + timing.accumulator >= 1.0f / timing.fps;
}

float short_of_next_frame(const afp_timeline::LayerTiming& timing, float dt)
{
    if (!reaches_next_frame(timing, dt)) {
        return dt;
    }
    float capped = std::max((1.0f / timing.fps - timing.accumulator) / std::fabs(timing.speed), 0.0f);
    for (int tries = 1; capped > 0.0f && reaches_next_frame(timing, capped); ++tries) {
        capped = tries < rounding_steps ? std::nextafter(capped, 0.0f) : 0.0f;
    }
    return capped;
}

}

PassAdvance FramePasses::plan(const LayerAdvance& advance)
{
    if (machine_handover::frame_start(advance.update)) {
        return plan_frame_start(advance);
    }
    return plan_before_frame_start(advance);
}

void FramePasses::advanced(std::uintptr_t layer, float accumulator)
{
    if (const auto half = m_half_steps.find(layer); half != m_half_steps.end()) {
        half->second.after = accumulator;
    }
}

PassAdvance FramePasses::plan_before_frame_start(const LayerAdvance& advance)
{
    if (advance.update != m_half_step_update) {
        m_half_steps.clear();
        m_half_step_update = advance.update;
    }
    const float accumulator = advance.timing.accumulator;
    m_half_steps[advance.layer] = {.dt = advance.dt, .before = accumulator, .after = accumulator};
    return {moving(advance) ? short_of_next_frame(advance.timing, advance.dt) : advance.dt, accumulator};
}

PassAdvance FramePasses::plan_frame_start(const LayerAdvance& advance) const
{
    const float accumulator = advance.timing.accumulator;
    HalfStep half{.dt = advance.dt, .before = accumulator, .after = accumulator};
    const auto found = m_half_steps.find(advance.layer);
    if (found != m_half_steps.end() && m_half_step_update + 1 == advance.update) {
        half = found->second;
    }
    const bool untouched = accumulator == half.after;
    return {advance.dt + half.dt, untouched ? half.before : accumulator};
}

}
