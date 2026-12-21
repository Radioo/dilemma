#pragma once

#include <cstdint>

namespace dilemma {

enum class TickSize {
    degrees30,
    degrees45,
    degrees60
};

class MenuTickFilter {
public:
    [[nodiscard]] int update(std::int64_t now_ms, int position);

private:
    struct Step {
        int direction = 0;
        int motion = 0;
    };

    [[nodiscard]] double elapsed_frames(std::int64_t now_ms);
    [[nodiscard]] int motion_to(int position);
    [[nodiscard]] Step slow_step(int motion, double frames);
    void decay_slow_motion(double frames);
    void follow_direction(int direction, double frames);

    bool m_started = false;
    std::int64_t m_last_ms = 0;
    int m_position = 0;
    int m_direction = 0;
    int m_candidate_direction = 0;
    double m_candidate_frames = 0.0;
    double m_slow_motion = 0.0;
};

class MenuTickCounter {
public:
    explicit MenuTickCounter(int counts_per_tick) : m_counts_per_tick(counts_per_tick) {}

    [[nodiscard]] int update(int motion, int frames_per_update);

private:
    int m_counts_per_tick;
    int m_remainder = 0;
    int m_idle_frames = 0;
};

[[nodiscard]] int accelerated_ticks(int ticks);
[[nodiscard]] int counts_per_tick(TickSize size);
[[nodiscard]] TickSize tick_size_of(int counts);

}
