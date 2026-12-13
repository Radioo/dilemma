#pragma once

#include <cstddef>
#include <cstdint>

namespace dilemma {

struct SongSyncReport {
    std::int64_t first_frame = 0;
    std::int64_t worst_error_frames = 0;
    unsigned nudges = 0;
    unsigned resyncs = 0;
    unsigned blocks = 0;
};

class SongClock {
public:
    static constexpr std::int64_t resync_frames = 529;
    static constexpr double error_smoothing = 1.0 / 64.0;

    SongClock(std::int64_t qpc_frequency, double sample_rate);

    void arm(std::int64_t start_qpc, double lead_seconds);
    void disarm();
    [[nodiscard]] bool armed() const;
    [[nodiscard]] std::int64_t block_start(std::int64_t audible_qpc, std::size_t frames);
    [[nodiscard]] const SongSyncReport& report() const;

private:
    [[nodiscard]] std::int64_t target_sample(std::int64_t audible_qpc) const;
    [[nodiscard]] std::int64_t corrected_frame(std::int64_t target, std::int64_t frame);
    [[nodiscard]] std::int64_t nudged_frame(std::int64_t error, std::int64_t frame);

    std::int64_t m_qpc_frequency;
    double m_sample_rate;
    bool m_armed = false;
    bool m_started = false;
    std::int64_t m_start_qpc = 0;
    double m_lead_seconds = 0.0;
    std::int64_t m_next_frame = 0;
    double m_filtered_error = 0.0;
    SongSyncReport m_report;
};

}
