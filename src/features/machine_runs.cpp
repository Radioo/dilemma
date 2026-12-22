#include "features/machine_handover.h"

#include "hook/register_calls.h"

#include <unordered_map>

namespace dilemma::machine_handover {

namespace {

struct Handover {
    std::uint64_t requested;
    std::uint64_t due;
    bool own;
};

std::unordered_map<std::uintptr_t, Handover> g_handovers;

enum class PendingChange {
    waiting,
    due,
    from_elsewhere
};

struct TakenHandover {
    PendingChange change;
    bool own;
};

TakenHandover take_handover(std::uintptr_t machine, std::uint64_t updates)
{
    const auto handover = g_handovers.find(machine);
    if (handover == g_handovers.end()) {
        return {PendingChange::from_elsewhere, false};
    }
    if (handover_waits(handover->second.requested, handover->second.due, updates)) {
        return {PendingChange::waiting, false};
    }
    const bool own = handover->second.own;
    g_handovers.erase(handover);
    return {PendingChange::due, own};
}

}

void note_request(std::uintptr_t machine, std::uint64_t update)
{
    g_handovers[machine] = {update, next_frame_start_after(update), false};
}

RunOutcome run_with_outcome(
    const Fields& fields, std::uintptr_t machine, std::uintptr_t function, std::uint64_t updates)
{
    bool own_switch = false;
    if (handover_pending(fields, machine)) {
        const TakenHandover taken = take_handover(machine, updates);
        if (taken.change == PendingChange::waiting) {
            count_held_run(fields, machine);
            return {0, false};
        }
        if (taken.change == PendingChange::from_elsewhere && !frame_start(updates)) {
            g_handovers[machine] = {updates - 1, updates + 1, false};
            count_held_run(fields, machine);
            return {0, false};
        }
        own_switch = taken.own;
    }
    const int result = register_calls::eax_of_esi_call(function, machine);
    if (handover_pending(fields, machine)) {
        g_handovers[machine] = {updates, handover_update(updates), true};
    }
    return {result, own_switch};
}

}
