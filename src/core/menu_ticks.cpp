#include "core/menu_ticks.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <limits>

namespace dilemma {

namespace {

constexpr int positions = 1024;
constexpr int half_turn = 512;
constexpr int glitch_counts = 170;
constexpr int slow_counts = 2;
constexpr double frames_per_ms = 0.12;
constexpr double slow_gain = 10.0;
constexpr double slow_direction = 30.0;
constexpr double slow_threshold = 60.0;
constexpr double slow_counts_per_unit = 0.1;
constexpr double direction_hold_frames = 5.0;
constexpr int idle_frames = 120;
constexpr int counts_per30_degrees = 85;
constexpr int counts_per45_degrees = 128;
constexpr int counts_per60_degrees = 170;

int sign(int value)
{
    return (value > 0) - (value < 0);
}

}

double MenuTickFilter::elapsed_frames(std::int64_t now_ms)
{
    if (!m_started) {
        m_last_ms = now_ms;
        m_started = true;
    }
    const double frames = static_cast<double>(now_ms - m_last_ms) * frames_per_ms;
    m_last_ms = now_ms;
    return frames;
}

int MenuTickFilter::motion_to(int position)
{
    int change = position - m_position;
    m_position = position;
    if (change >= half_turn) {
        change -= positions;
    }
    return std::abs(change) < glitch_counts ? change : 0;
}

void MenuTickFilter::decay_slow_motion(double frames)
{
    const double remaining = std::fabs(m_slow_motion);
    if (remaining <= std::max(1.0, remaining) * std::numeric_limits<double>::epsilon()) {
        return;
    }
    const double decay = m_slow_motion * frames / remaining;
    m_slow_motion = remaining >= std::fabs(decay) ? m_slow_motion - decay : 0.0;
}

MenuTickFilter::Step MenuTickFilter::slow_step(int motion, double frames)
{
    m_slow_motion += slow_gain * motion * frames;
    const double magnitude = std::fabs(m_slow_motion);
    Step step;
    if (magnitude >= slow_direction) {
        step.direction = m_slow_motion > 0.0 ? 1 : -1;
    }
    if (magnitude >= slow_threshold) {
        const auto counts = static_cast<int>((magnitude - slow_threshold) * slow_counts_per_unit);
        step.motion = m_slow_motion <= 0.0 ? -counts : counts;
        m_slow_motion -= slow_gain * step.motion;
    }
    decay_slow_motion(frames);
    return step;
}

void MenuTickFilter::follow_direction(int direction, double frames)
{
    if (direction == m_direction) {
        m_candidate_frames = 0.0;
        return;
    }
    if (direction == m_candidate_direction) {
        m_candidate_frames += frames;
    } else {
        m_candidate_direction = direction;
        m_candidate_frames = 0.0;
    }
    if (m_candidate_frames >= direction_hold_frames) {
        m_direction = m_candidate_direction;
    }
}

int MenuTickFilter::update(std::int64_t now_ms, int position)
{
    const double frames = elapsed_frames(now_ms);
    const int motion = motion_to(position);
    Step step{sign(motion), motion};
    if (std::abs(motion) > slow_counts) {
        m_slow_motion = 0.0;
    } else {
        step = slow_step(motion, frames);
    }
    follow_direction(step.direction, frames);
    if (step.direction != m_direction || m_direction == 0) {
        return 0;
    }
    return step.motion;
}

int MenuTickCounter::update(int motion, int frames_per_update)
{
    if (motion == 0) {
        m_idle_frames += frames_per_update;
        if (m_idle_frames >= idle_frames) {
            m_remainder = 0;
        }
    } else {
        m_idle_frames = 0;
    }
    const int total = m_remainder + motion;
    m_remainder = total % m_counts_per_tick;
    return total / m_counts_per_tick;
}

int accelerated_ticks(int ticks)
{
    const int size = std::abs(ticks);
    if (size <= 1) {
        return ticks;
    }
    if (size <= 3) {
        return 3 * ticks / 2;
    }
    return 2 * ticks;
}

int counts_per_tick(TickSize size)
{
    switch (size) {
    case TickSize::degrees45:
        return counts_per45_degrees;
    case TickSize::degrees60:
        return counts_per60_degrees;
    case TickSize::degrees30:
        break;
    }
    return counts_per30_degrees;
}

TickSize tick_size_of(int counts)
{
    if (counts == counts_per45_degrees) {
        return TickSize::degrees45;
    }
    if (counts == counts_per60_degrees) {
        return TickSize::degrees60;
    }
    return TickSize::degrees30;
}

}
