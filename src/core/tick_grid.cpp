#include "core/tick_grid.h"

#include <cmath>

namespace dilemma {

void TickGrid::start_tick(std::int64_t now, std::int64_t tick_period, std::int64_t frequency)
{
    const long renders = std::lround(render_hz * static_cast<double>(tick_period) / static_cast<double>(frequency));
    m_renders = renders < 1 ? 1 : static_cast<int>(renders);
    m_slot_period = tick_period / m_renders;
    const std::int64_t expected = m_tick_time + tick_period;
    m_tick_time = m_tick_time == 0 || now - expected > resync_ticks * tick_period ? now : expected;
    m_render = 0;
}

void TickGrid::start_render(int render)
{
    m_render = render;
}

void TickGrid::finish_tick()
{
    m_render = m_renders - 1;
}

void TickGrid::slide(std::int64_t shift)
{
    m_tick_time += shift;
}

int TickGrid::renders() const
{
    return m_renders;
}

bool TickGrid::final_render() const
{
    return m_render + 1 == m_renders;
}

std::int64_t TickGrid::picture_period() const
{
    return m_slot_period;
}

std::int64_t TickGrid::display_time() const
{
    return m_tick_time + m_slot_period * (m_render + 1);
}

bool TickGrid::too_late_to_present(std::int64_t now) const
{
    return now > display_time() + m_slot_period;
}

}
