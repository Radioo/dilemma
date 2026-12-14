#include "features/resumed_tasks.h"

#include "features/machine_handover.h"

#include <unordered_map>

namespace dilemma::resumed_tasks {

namespace {

std::unordered_map<std::int32_t, std::uint64_t> g_first_updates;

}

std::uint64_t first_update(std::uint64_t resume_update)
{
    return machine_handover::next_frame_start_after(resume_update + 1);
}

void note_resume(std::int32_t task, std::uint64_t resume_update)
{
    g_first_updates[task] = first_update(resume_update);
}

Turn take_turn(std::int32_t task, std::uint64_t update)
{
    const auto resumed = g_first_updates.find(task);
    if (resumed == g_first_updates.end()) {
        return Turn::free;
    }
    if (update < resumed->second) {
        return Turn::held;
    }
    g_first_updates.erase(resumed);
    return Turn::first;
}

}
