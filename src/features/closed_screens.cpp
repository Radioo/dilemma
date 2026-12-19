#include "features/closed_screens.h"

#include "features/machine_handover.h"

namespace dilemma::closed_screens {

void ClosedScreens::drawn(std::uintptr_t screen, std::uint64_t update)
{
    m_last_drawn[screen] = update;
}

void ClosedScreens::closed(std::uintptr_t screen, std::uint64_t update)
{
    const auto last_drawn = m_last_drawn.find(screen);
    if (last_drawn == m_last_drawn.end()) {
        return;
    }
    if (last_drawn->second == update && machine_handover::frame_start(update)) {
        m_kept_update = update + 1;
    }
    m_last_drawn.erase(last_drawn);
}

bool ClosedScreens::keeps_last_picture(std::uint64_t update) const
{
    return update != 0 && update == m_kept_update;
}

}
