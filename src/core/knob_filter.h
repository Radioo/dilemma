#pragma once

#include <cstdint>
#include <deque>

namespace dilemma {

class KnobFilter {
public:
    [[nodiscard]] int update(std::int64_t now_ms, int delta, int frames_per_update);

private:
    struct Sample {
        std::int64_t ms;
        int delta;
        double turn;
        double change;
    };

    struct Stable {
        int delta = 0;
        double turn = 0.0;
    };

    void record(std::int64_t now_ms, int accepted);
    [[nodiscard]] Stable stable_sample(int frames_per_update) const;
    [[nodiscard]] Stable without_reversal(std::int64_t now_ms, Stable stable, int frames_per_update);

    std::deque<Sample> m_history;
    double m_output_turn = 0.0;
    bool m_moving = false;
    bool m_slowing = false;
    int m_moving_direction = 0;
    std::int64_t m_hold_until_ms = 0;
};

}
