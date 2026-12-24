#include "features/near_timing.h"

namespace dilemma::near_timing {

namespace {

constexpr std::size_t grades = 3;

struct Latest {
    Judgement judgement;
    std::chrono::steady_clock::time_point at;
};

std::array<int, timings> g_counts{};
std::array<std::optional<Latest>, grades> g_latest{};

void remember(const Judgement& judgement)
{
    g_latest[static_cast<std::size_t>(judgement.grade)]
        = Latest{.judgement = judgement, .at = std::chrono::steady_clock::now()};
}

}

void reset()
{
    g_counts = {};
    g_latest = {};
}

void record(std::int32_t offset)
{
    const Judgement judgement{.grade = Grade::near_hit, .offset = offset};
    ++g_counts[static_cast<std::size_t>(judgement.timing())];
    remember(judgement);
}

void record_critical(std::int32_t offset)
{
    remember({.grade = offset == 0 ? Grade::exact : Grade::critical, .offset = offset});
}

const std::array<int, timings>& counts()
{
    return g_counts;
}

int total()
{
    return g_counts[0] + g_counts[1];
}

std::optional<Judgement> latest_within(std::chrono::steady_clock::duration window, Grade widest)
{
    std::optional<Latest> latest;
    for (std::size_t grade = 0; grade <= static_cast<std::size_t>(widest); ++grade) {
        const std::optional<Latest>& candidate = g_latest[grade];
        if (candidate && (!latest || candidate->at > latest->at)) {
            latest = candidate;
        }
    }
    if (!latest || std::chrono::steady_clock::now() - latest->at >= window) {
        return std::nullopt;
    }
    return latest->judgement;
}

}
