#include "features/machine_handover.h"

#include "core/memory.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>

TEST_CASE("a change requested on a frame's first update takes effect on the next frame's first update")
{
    using dilemma::machine_handover::handover_update;
    CHECK(handover_update(100) == 102);
    CHECK(handover_update(0) == 2);
}

TEST_CASE("a change requested on a frame's second update waits for the frame after the next")
{
    using dilemma::machine_handover::handover_update;
    CHECK(handover_update(101) == 104);
    CHECK(handover_update(1) == 4);
}

TEST_CASE("frames start on even updates")
{
    using dilemma::machine_handover::frame_start;
    CHECK(frame_start(0));
    CHECK_FALSE(frame_start(1));
    CHECK(frame_start(102));
}

TEST_CASE("a machine run again on the update of its own request takes the change at once")
{
    using dilemma::machine_handover::handover_waits;
    CHECK_FALSE(handover_waits(100, 102, 100));
    CHECK(handover_waits(100, 102, 101));
    CHECK_FALSE(handover_waits(100, 102, 102));
}

TEST_CASE("a change set from outside takes effect at the next frame start, or at once on the same update")
{
    using dilemma::machine_handover::handover_waits;
    using dilemma::machine_handover::next_frame_start_after;
    CHECK(next_frame_start_after(100) == 102);
    CHECK(next_frame_start_after(101) == 102);
    CHECK_FALSE(handover_waits(101, next_frame_start_after(101), 101));
    CHECK(handover_waits(100, next_frame_start_after(100), 101));
}

TEST_CASE("a change on a frame's first update leaves the rest of that frame to the old state")
{
    using dilemma::machine_handover::later_in_same_frame;
    CHECK_FALSE(later_in_same_frame(100, 100));
    CHECK(later_in_same_frame(100, 101));
    CHECK_FALSE(later_in_same_frame(100, 102));
}

TEST_CASE("a change on a frame's last update leaves nothing of that frame to the old state")
{
    using dilemma::machine_handover::later_in_same_frame;
    CHECK_FALSE(later_in_same_frame(101, 101));
    CHECK_FALSE(later_in_same_frame(101, 102));
}

namespace {

struct CountedMachine {
    std::array<std::int32_t, 16> words{};

    [[nodiscard]] std::uintptr_t at() { return dilemma::address_of(words.data()); }
};

}

TEST_CASE("a machine that ran outside the update loop counts a whole frame of runs")
{
    using dilemma::machine_handover::member_state_func;
    CountedMachine machine;
    member_state_func.state_runs.set(machine.at(), 4);
    member_state_func.sub_state_runs.set(machine.at(), 2);
    const dilemma::machine_handover::RunCounts before
        = dilemma::machine_handover::run_counts(member_state_func, machine.at());
    member_state_func.state_runs.set(machine.at(), 5);
    member_state_func.sub_state_runs.set(machine.at(), 3);
    dilemma::machine_handover::count_run_as_frame(member_state_func, machine.at(), before);
    CHECK(member_state_func.state_runs.get(machine.at()) == 6);
    CHECK(member_state_func.sub_state_runs.get(machine.at()) == 4);
}

TEST_CASE("a machine that did not run outside the update loop keeps its run counts")
{
    using dilemma::machine_handover::state_func;
    CountedMachine machine;
    state_func.state_runs.set(machine.at(), 4);
    state_func.sub_state_runs.set(machine.at(), 2);
    const dilemma::machine_handover::RunCounts before = dilemma::machine_handover::run_counts(state_func, machine.at());
    dilemma::machine_handover::count_run_as_frame(state_func, machine.at(), before);
    CHECK(state_func.state_runs.get(machine.at()) == 4);
    CHECK(state_func.sub_state_runs.get(machine.at()) == 2);
}

TEST_CASE("a run held back for a sub-state change still counts on the state's run counter")
{
    using dilemma::machine_handover::member_state_func;
    CountedMachine machine;
    member_state_func.owner.set(machine.at(), 0x2000);
    member_state_func.current.set(machine.at(), 0x3000);
    member_state_func.enabled.set(machine.at(), 1);
    member_state_func.sub_state_pending.set(machine.at(), 1);
    member_state_func.state_runs.set(machine.at(), 1);
    member_state_func.sub_state_runs.set(machine.at(), 1);
    dilemma::machine_handover::count_held_run(member_state_func, machine.at());
    CHECK(member_state_func.state_runs.get(machine.at()) == 2);
    CHECK(member_state_func.sub_state_runs.get(machine.at()) == 1);
}

TEST_CASE("a run held back for a state change leaves the run counters to the switch")
{
    using dilemma::machine_handover::state_func;
    CountedMachine machine;
    state_func.owner.set(machine.at(), 0x2000);
    state_func.current.set(machine.at(), 0x3000);
    state_func.enabled.set(machine.at(), 1);
    state_func.pending.set(machine.at(), 0x1000);
    state_func.sub_state_pending.set(machine.at(), 1);
    state_func.state_runs.set(machine.at(), 7);
    dilemma::machine_handover::count_held_run(state_func, machine.at());
    CHECK(state_func.state_runs.get(machine.at()) == 7);
}

TEST_CASE("a held back run of a stopped machine does not count")
{
    using dilemma::machine_handover::member_state_func;
    CountedMachine machine;
    member_state_func.owner.set(machine.at(), 0x2000);
    member_state_func.current.set(machine.at(), 0x3000);
    member_state_func.sub_state_pending.set(machine.at(), 1);
    member_state_func.state_runs.set(machine.at(), 1);
    dilemma::machine_handover::count_held_run(member_state_func, machine.at());
    CHECK(member_state_func.state_runs.get(machine.at()) == 1);
}

TEST_CASE("a run skipped between frames counts on both run counters")
{
    using dilemma::machine_handover::state_func;
    CountedMachine machine;
    state_func.owner.set(machine.at(), 0x2000);
    state_func.current.set(machine.at(), 0x3000);
    state_func.enabled.set(machine.at(), 1);
    state_func.state_runs.set(machine.at(), 5);
    state_func.sub_state_runs.set(machine.at(), 3);
    dilemma::machine_handover::count_skipped_run(state_func, machine.at());
    CHECK(state_func.state_runs.get(machine.at()) == 6);
    CHECK(state_func.sub_state_runs.get(machine.at()) == 4);
}

TEST_CASE("a state that has not run yet keeps its first run when a run is skipped")
{
    using dilemma::machine_handover::member_state_func;
    CountedMachine machine;
    member_state_func.owner.set(machine.at(), 0x2000);
    member_state_func.current.set(machine.at(), 0x3000);
    member_state_func.enabled.set(machine.at(), 1);
    dilemma::machine_handover::count_skipped_run(member_state_func, machine.at());
    CHECK(member_state_func.state_runs.get(machine.at()) == 0);
    CHECK(member_state_func.sub_state_runs.get(machine.at()) == 0);
}

TEST_CASE("a stopped machine does not count a skipped run")
{
    using dilemma::machine_handover::state_func;
    CountedMachine machine;
    state_func.owner.set(machine.at(), 0x2001);
    state_func.current.set(machine.at(), 0x3000);
    state_func.state_runs.set(machine.at(), 5);
    dilemma::machine_handover::count_skipped_run(state_func, machine.at());
    CHECK(state_func.state_runs.get(machine.at()) == 5);
}
