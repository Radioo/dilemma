#include "features/machine_handover.h"

#include "hook/register_calls.h"

#include <unordered_map>

namespace dilemma::machine_handover {

namespace {

constexpr std::uint64_t updates_per_frame = 2;

struct Handover {
    std::uint64_t requested;
    std::uint64_t due;
    bool own;
};

std::unordered_map<std::uintptr_t, Handover> g_handovers;

bool runs_its_state(const Fields& fields, std::uintptr_t machine)
{
    return fields.owner.get(machine) != 0 && fields.current.get(machine) != 0 && fields.enabled.get(machine) != 0;
}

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

bool handover_pending(const Fields& fields, std::uintptr_t machine)
{
    return fields.pending.get(machine) != 0 || fields.sub_state_pending.get(machine) != 0;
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

bool later_in_same_frame(std::uint64_t changed, std::uint64_t update)
{
    return update > changed && update < next_frame_start_after(changed);
}

void note_request(std::uintptr_t machine, std::uint64_t update)
{
    g_handovers[machine] = {update, next_frame_start_after(update), false};
}

RunCounts run_counts(const Fields& fields, std::uintptr_t machine)
{
    return {fields.state_runs.get(machine), fields.sub_state_runs.get(machine)};
}

void count_run_as_frame(const Fields& fields, std::uintptr_t machine, RunCounts before)
{
    const RunCounts after = run_counts(fields, machine);
    if (after == before) {
        return;
    }
    fields.state_runs.set(machine, after.state + 1);
    fields.sub_state_runs.set(machine, after.sub_state + 1);
}

void count_held_run(const Fields& fields, std::uintptr_t machine)
{
    if (!runs_its_state(fields, machine) || fields.pending.get(machine) != 0) {
        return;
    }
    fields.state_runs.set(machine, fields.state_runs.get(machine) + 1);
}

void count_skipped_run(const Fields& fields, std::uintptr_t machine)
{
    const RunCounts counts = run_counts(fields, machine);
    if (!runs_its_state(fields, machine) || counts.state == 0) {
        return;
    }
    fields.state_runs.set(machine, counts.state + 1);
    fields.sub_state_runs.set(machine, counts.sub_state + 1);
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
