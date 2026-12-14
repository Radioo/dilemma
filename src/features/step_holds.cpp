#include "features/step_holds.h"

#include "features/machine_handover.h"

namespace dilemma::step_holds {

void StepHolds::changed(std::uintptr_t owner, std::uint64_t update)
{
    m_changes[owner] = update;
}

bool StepHolds::held(std::uintptr_t owner, std::uint64_t update)
{
    const auto change = m_changes.find(owner);
    if (change == m_changes.end()) {
        return false;
    }
    if (machine_handover::later_in_same_frame(change->second, update)) {
        return true;
    }
    m_changes.erase(change);
    return false;
}

}
