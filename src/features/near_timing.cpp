#include "features/near_timing.h"

namespace dilemma::near_timing {

namespace {

struct Latest {
    Timing timing;
    std::chrono::steady_clock::time_point at;
};

std::array<int, timings> g_counts{};
std::optional<Latest> g_latest;

}

void reset()
{
    g_counts = {};
    g_latest.reset();
}

void record(std::int32_t offset)
{
    const Timing timing = offset < 0 ? Timing::fast : Timing::slow;
    ++g_counts[static_cast<std::size_t>(timing)];
    g_latest = Latest{timing, std::chrono::steady_clock::now()};
}

const std::array<int, timings>& counts()
{
    return g_counts;
}

int total()
{
    return g_counts[0] + g_counts[1];
}

std::optional<Timing> latest_within(std::chrono::steady_clock::duration window)
{
    if (!g_latest || std::chrono::steady_clock::now() - g_latest->at >= window) {
        return std::nullopt;
    }
    return g_latest->timing;
}

}
