#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>

namespace dilemma {

class DeviceClock {
public:
    static constexpr std::size_t window_blocks = 200;

    DeviceClock(std::int64_t qpc_frequency, double sample_rate);

    [[nodiscard]] std::int64_t block_started(std::int64_t callback_qpc, std::size_t frames);

private:
    double m_qpc_per_frame;
    std::int64_t m_frames_before = 0;
    std::deque<double> m_offsets;
};

}
