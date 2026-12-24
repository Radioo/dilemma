#include "features/menu_countdown.h"

#include "core/sighting.h"

namespace dilemma::menu_countdown {

namespace {

Sighting g_seen;
int g_seconds = 0;

}

void see(int seconds)
{
    g_seen.see();
    g_seconds = seconds;
}

void count_update()
{
    g_seen.count_update();
}

std::optional<int> seconds_left()
{
    return g_seen.recent() ? std::optional{g_seconds} : std::nullopt;
}

}
