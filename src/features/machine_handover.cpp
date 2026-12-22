#include "features/machine_handover.h"

namespace dilemma::machine_handover {

namespace {

constexpr std::uint64_t updates_per_frame = 2;

bool runs_its_state(const Fields& fields, std::uintptr_t machine)
{
    return fields.owner.get(machine) != 0 && fields.current.get(machine) != 0 && fields.enabled.get(machine) != 0;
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

}
