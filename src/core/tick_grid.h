#pragma once

#include <cstdint>

namespace dilemma {

class TickGrid {
public:
    static constexpr double render_hz = 120.0;
    static constexpr std::int64_t resync_ticks = 8;

    void start_tick(std::int64_t now, std::int64_t tick_period, std::int64_t frequency);
    void start_render(int render);
    void finish_tick();
    void slide(std::int64_t shift);

    [[nodiscard]] int renders() const;
    [[nodiscard]] bool final_render() const;
    [[nodiscard]] std::int64_t picture_period() const;
    [[nodiscard]] std::int64_t display_time() const;
    [[nodiscard]] bool too_late_to_present(std::int64_t now) const;

private:
    std::int64_t m_tick_time = 0;
    std::int64_t m_slot_period = 0;
    int m_renders = 1;
    int m_render = 0;
};

}
