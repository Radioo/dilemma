#include "core/knob_filter.h"

#include <cmath>
#include <cstdlib>
#include <ranges>

namespace dilemma {

namespace {

constexpr int dead_zone_per_frame = 96;
constexpr double counts_per_turn = 65535.0;
constexpr double history_ms = 1000.0 / 12.0;
constexpr std::int64_t reversal_hold_ms = 100;
constexpr double max_turn_per_frame = 0.2;
constexpr double max_change_per_frame = 0.05;
constexpr double motion_per_frame = 0.01;

int direction_of(double turn)
{
    return (turn > 0.0) - (turn < 0.0);
}

}

void KnobFilter::record(std::int64_t now_ms, int accepted)
{
    const double turn = accepted / counts_per_turn;
    const double change = m_history.empty() ? turn : turn - m_history.back().turn;
    m_history.push_back({now_ms, accepted, turn, change});
    while (static_cast<double>(now_ms - m_history.front().ms) > history_ms) {
        m_history.pop_front();
    }
}

KnobFilter::Stable KnobFilter::stable_sample(int frames_per_update) const
{
    for (const Sample& sample : std::views::reverse(m_history)) {
        if (std::abs(sample.change) < max_change_per_frame * frames_per_update
            && std::abs(sample.turn) < max_turn_per_frame * frames_per_update) {
            return {sample.delta, sample.turn};
        }
    }
    return {};
}

KnobFilter::Stable KnobFilter::without_reversal(std::int64_t now_ms, Stable stable, int frames_per_update)
{
    const double motion = motion_per_frame * frames_per_update;
    const int direction = direction_of(stable.turn);
    if (m_hold_until_ms < now_ms) {
        m_moving = false;
        m_slowing = false;
    }
    if (std::abs(stable.turn) > motion) {
        m_moving = true;
        m_hold_until_ms = now_ms + reversal_hold_ms;
        m_moving_direction = direction;
    }
    if (std::abs(stable.turn) < std::abs(m_output_turn)) {
        m_slowing = true;
    }
    const bool reversing = m_moving && m_slowing && m_moving_direction != direction;
    if (reversing && now_ms < m_hold_until_ms && std::abs(stable.turn) < motion) {
        return {};
    }
    return stable;
}

int KnobFilter::update(std::int64_t now_ms, int delta, int frames_per_update)
{
    const int accepted = std::abs(delta) <= dead_zone_per_frame * frames_per_update ? 0 : delta;
    record(now_ms, accepted);
    const Stable stable = without_reversal(now_ms, stable_sample(frames_per_update), frames_per_update);
    m_output_turn = stable.turn;
    return stable.delta;
}

}
