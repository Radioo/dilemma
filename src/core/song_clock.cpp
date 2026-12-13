#include "core/song_clock.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace dilemma {

SongClock::SongClock(std::int64_t qpc_frequency, double sample_rate)
    : m_qpc_frequency(qpc_frequency), m_sample_rate(sample_rate)
{
}

void SongClock::arm(std::int64_t start_qpc, double lead_seconds)
{
    m_armed = true;
    m_started = false;
    m_start_qpc = start_qpc;
    m_lead_seconds = lead_seconds;
    m_filtered_error = 0.0;
    m_report = {};
}

void SongClock::disarm()
{
    m_armed = false;
}

bool SongClock::armed() const
{
    return m_armed;
}

std::int64_t SongClock::target_sample(std::int64_t audible_qpc) const
{
    const double seconds = static_cast<double>(audible_qpc - m_start_qpc) / static_cast<double>(m_qpc_frequency);
    return std::llround((seconds + m_lead_seconds) * m_sample_rate);
}

std::int64_t SongClock::nudged_frame(std::int64_t error, std::int64_t frame)
{
    m_filtered_error += (static_cast<double>(error) - m_filtered_error) * error_smoothing;
    if (m_filtered_error >= 1.0) {
        m_filtered_error -= 1.0;
        ++m_report.nudges;
        return frame + 1;
    }
    if (m_filtered_error <= -1.0) {
        m_filtered_error += 1.0;
        ++m_report.nudges;
        return frame - 1;
    }
    return frame;
}

std::int64_t SongClock::corrected_frame(std::int64_t target, std::int64_t frame)
{
    const std::int64_t error = target - frame;
    m_report.worst_error_frames = std::max(m_report.worst_error_frames, std::llabs(error));
    if (std::llabs(error) > resync_frames) {
        m_filtered_error = 0.0;
        ++m_report.resyncs;
        return target;
    }
    return nudged_frame(error, frame);
}

std::int64_t SongClock::block_start(std::int64_t audible_qpc, std::size_t frames)
{
    const std::int64_t target = target_sample(audible_qpc);
    std::int64_t frame = m_next_frame;
    if (!m_started) {
        m_started = true;
        frame = target;
        m_report.first_frame = target;
    } else {
        frame = corrected_frame(target, frame);
    }
    ++m_report.blocks;
    m_next_frame = frame + static_cast<std::int64_t>(frames);
    return frame;
}

const SongSyncReport& SongClock::report() const
{
    return m_report;
}

}
