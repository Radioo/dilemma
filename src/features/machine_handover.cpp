#include "features/machine_handover.h"

#include "hook/register_calls.h"

#include <unordered_map>

namespace dilemma::machine_handover {

namespace {

constexpr std::uint64_t updates_per_frame = 2;

struct Handover {
    std::uint64_t requested;
    std::uint64_t due;
};

std::unordered_map<std::uintptr_t, Handover> g_handovers;

bool handover_pending(const Fields& fields, std::uintptr_t machine)
{
    return fields.pending.get(machine) != 0 || fields.sub_state_pending.get(machine) != 0;
}

enum class PendingChange {
    waiting,
    due,
    from_elsewhere
};

PendingChange take_handover(std::uintptr_t machine, std::uint64_t updates)
{
    const auto handover = g_handovers.find(machine);
    if (handover == g_handovers.end()) {
        return PendingChange::from_elsewhere;
    }
    if (handover_waits(handover->second.requested, handover->second.due, updates)) {
        return PendingChange::waiting;
    }
    g_handovers.erase(handover);
    return PendingChange::due;
}

}

bool frame_start(std::uint64_t update)
{
    return update % updates_per_frame == 0;
}

bool handover_waits(std::uint64_t requested, std::uint64_t due, std::uint64_t update)
{
    return update != requested && update < due;
}

std::uint64_t handover_update(std::uint64_t request_update)
{
    const std::uint64_t earliest = request_update + updates_after_handover;
    return frame_start(earliest) ? earliest : earliest + 1;
}

std::uint64_t next_frame_start_after(std::uint64_t update)
{
    return frame_start(update + 1) ? update + 1 : update + updates_per_frame;
}

void note_request(std::uintptr_t machine, std::uint64_t update)
{
    g_handovers[machine] = {update, next_frame_start_after(update)};
}

int run(const Fields& fields, std::uintptr_t machine, std::uintptr_t function, std::uint64_t updates)
{
    if (handover_pending(fields, machine)) {
        const PendingChange change = take_handover(machine, updates);
        if (change == PendingChange::waiting) {
            return 0;
        }
        if (change == PendingChange::from_elsewhere && !frame_start(updates)) {
            g_handovers[machine] = {updates - 1, updates + 1};
            return 0;
        }
    }
    const int result = register_calls::eax_of_esi_call(function, machine);
    if (handover_pending(fields, machine)) {
        g_handovers[machine] = {updates, handover_update(updates)};
    }
    return result;
}

}
