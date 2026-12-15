#include "features/machine_hold.h"

namespace dilemma {

namespace {

constexpr int state_ran = 1;

}

MachineHold::MachineHold(RunsOnBothUpdates runs_on_both_updates) : m_runs_on_both_updates(runs_on_both_updates)
{
}

int MachineHold::run(
    const machine_handover::Fields& fields, std::uintptr_t machine, std::uintptr_t function, std::uint64_t update)
{
    m_switch_holds.before_run(machine);
    if (waits_for_the_next_frame(fields, machine, update)) {
        machine_handover::count_skipped_run(fields, machine);
        return state_ran;
    }
    const std::uintptr_t state_before = fields.current.get(machine);
    const machine_handover::RunCounts runs_before = machine_handover::run_counts(fields, machine);
    const machine_handover::RunOutcome outcome = machine_handover::run_with_outcome(fields, machine, function, update);
    if (outcome.own_switch) {
        m_switch_holds.after_own_switch(fields, machine, state_before, update);
    }
    if (m_runs_count_frames) {
        machine_handover::count_run_as_frame(fields, machine, runs_before);
    }
    return outcome.result;
}

void MachineHold::start_update(std::uint64_t update)
{
    m_switch_holds.start_update(update);
}

void MachineHold::forget(std::uintptr_t block, std::size_t size)
{
    m_switch_holds.forget(block, size);
}

void MachineHold::count_runs_as_frames(bool counting)
{
    m_runs_count_frames = counting;
}

bool MachineHold::waits_for_the_next_frame(
    const machine_handover::Fields& fields, std::uintptr_t machine, std::uint64_t update) const
{
    return !machine_handover::frame_start(update) && !m_runs_count_frames
        && !machine_handover::handover_pending(fields, machine) && !m_runs_on_both_updates(fields.current.get(machine));
}

}
