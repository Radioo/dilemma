#include "core/song_position.h"

#include <algorithm>
#include <cmath>
#include <span>

namespace dilemma::song_position {

namespace {

constexpr double exclusive_period_ms = 3.0;
constexpr double exclusive_periods_ahead = 2.5;

}

std::int32_t heard_ms(std::int32_t played_ms, std::int32_t shift_ms)
{
    if (played_ms <= 0) {
        return played_ms;
    }
    return std::max(0, played_ms + shift_ms);
}

std::int32_t output_shift_ms(double ms_until_mixed_is_heard)
{
    return static_cast<std::int32_t>(
        std::lround(exclusive_period_ms * exclusive_periods_ahead - ms_until_mixed_is_heard));
}

double HeardStart::steady(double observed_ms, std::int32_t position_ms)
{
    const bool new_song = position_ms < m_last_position_ms;
    if (new_song) {
        m_count = 0;
    }
    m_last_position_ms = position_ms;
    m_recent.at(m_count % readings) = observed_ms;
    ++m_count;
    return *std::ranges::min_element(std::span(m_recent).first(std::min(m_count, readings)));
}

}
