#include "hook/qpc_wait.h"

namespace dilemma {

namespace {

constexpr std::int64_t spin_microseconds = 1500;
constexpr std::int64_t microseconds_per_second = 1000000;
constexpr std::int64_t timer_units_per_microsecond = 10;

}

QpcWait::QpcWait()
    : m_timer(CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS))
{
    LARGE_INTEGER frequency;
    QueryPerformanceFrequency(&frequency);
    m_frequency = frequency.QuadPart;
}

std::int64_t QpcWait::frequency() const
{
    return m_frequency;
}

std::int64_t QpcWait::now()
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return now.QuadPart;
}

void QpcWait::until(std::int64_t target) const
{
    const std::int64_t sleep_us = (target - now()) * microseconds_per_second / m_frequency - spin_microseconds;
    if (sleep_us > 0 && m_timer != nullptr) {
        LARGE_INTEGER due;
        due.QuadPart = -sleep_us * timer_units_per_microsecond;
        SetWaitableTimer(m_timer, &due, 0, nullptr, nullptr, FALSE);
        WaitForSingleObject(m_timer, INFINITE);
    }
    while (now() < target) {
        YieldProcessor();
    }
}

}
