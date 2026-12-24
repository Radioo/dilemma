#pragma once

#include "sub_screen/screen_rate.h"

namespace dilemma::sub_screen {

class SlideCue {
public:
    void count_update() { ++m_updates_since_cue; }

    [[nodiscard]] bool due()
    {
        if (m_updates_since_cue < shortest_interval) {
            return false;
        }
        m_updates_since_cue = 0;
        return true;
    }

private:
    static constexpr int shortest_interval_ms = 30;
    static constexpr int milliseconds_per_second = 1000;
    static constexpr int shortest_interval
        = (shortest_interval_ms * updates_per_second + milliseconds_per_second - 1) / milliseconds_per_second;

    int m_updates_since_cue = shortest_interval;
};

}
