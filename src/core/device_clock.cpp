#include "core/device_clock.h"

#include <algorithm>
#include <cmath>

namespace dilemma {

DeviceClock::DeviceClock(std::int64_t qpc_frequency, double sample_rate)
    : m_qpc_per_frame(static_cast<double>(qpc_frequency) / sample_rate)
{
}

std::int64_t DeviceClock::block_started(std::int64_t callback_qpc, std::size_t frames)
{
    const double device_time = static_cast<double>(m_frames_before) * m_qpc_per_frame;
    m_offsets.push_back(static_cast<double>(callback_qpc) - device_time);
    if (m_offsets.size() > window_blocks) {
        m_offsets.pop_front();
    }
    const double offset = *std::ranges::min_element(m_offsets);
    m_frames_before += static_cast<std::int64_t>(frames);
    return std::llround(device_time + offset);
}

}
