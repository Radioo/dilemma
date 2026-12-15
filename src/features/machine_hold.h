#pragma once

#include "features/machine_handover.h"
#include "features/switch_holds.h"

#include <cstddef>
#include <cstdint>

namespace dilemma {

class MachineHold {
public:
    using RunsOnBothUpdates = bool (*)(std::uintptr_t state);

    explicit MachineHold(RunsOnBothUpdates runs_on_both_updates);

    int run(
        const machine_handover::Fields& fields, std::uintptr_t machine, std::uintptr_t function, std::uint64_t update);
    void start_update(std::uint64_t update);
    void forget(std::uintptr_t block, std::size_t size);
    void count_runs_as_frames(bool counting);

private:
    [[nodiscard]] bool waits_for_the_next_frame(
        const machine_handover::Fields& fields, std::uintptr_t machine, std::uint64_t update) const;

    RunsOnBothUpdates m_runs_on_both_updates;
    switch_holds::SwitchHolds m_switch_holds;
    bool m_runs_count_frames = false;
};

}
