#include "features/task_attaches.h"

#include "features/resumed_tasks.h"

namespace dilemma::task_attaches {

Dispatch TaskAttaches::dispatch(std::uintptr_t task, bool created, std::uint64_t update)
{
    const auto pending = m_attach_updates.find(task);
    if (pending != m_attach_updates.end()) {
        if (update < pending->second) {
            return Dispatch::hold;
        }
        m_attach_updates.erase(pending);
        return Dispatch::attach;
    }
    if (!created) {
        return Dispatch::run;
    }
    m_attach_updates[task] = resumed_tasks::first_update(update - 1);
    return Dispatch::hold;
}

bool TaskAttaches::held(std::uintptr_t task) const
{
    return m_attach_updates.contains(task);
}

}
