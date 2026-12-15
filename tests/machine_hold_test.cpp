#include "features/machine_hold.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "hook/game_module.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>

namespace {

using dilemma::MachineHold;
using dilemma::machine_handover::member_state_func;

constexpr std::uintptr_t state_with_motion = 0x3000;
constexpr std::uintptr_t state_without_motion = 0x4000;
constexpr int run_result = 7;

bool has_motion(std::uintptr_t state)
{
    return state == state_with_motion;
}

__declspec(naked) void count_a_run()
{
    __asm {
        inc dword ptr [esi + 0x34]
        inc dword ptr [esi + 0x38]
        mov eax, 7
        ret
    }
}

struct RunningMachine {
    std::array<std::int32_t, 16> words{};

    explicit RunningMachine(std::uintptr_t state)
    {
        member_state_func.owner.set(at(), 0x2000);
        member_state_func.current.set(at(), state);
        member_state_func.enabled.set(at(), 1);
        member_state_func.state_runs.set(at(), 1);
        member_state_func.sub_state_runs.set(at(), 1);
    }

    [[nodiscard]] std::uintptr_t at() { return dilemma::address_of(words.data()); }
    [[nodiscard]] std::int32_t runs() { return member_state_func.state_runs.get(at()); }
};

int run(MachineHold& hold, RunningMachine& machine, std::uint64_t update)
{
    const std::uintptr_t function = dilemma::address_of(dilemma::game::code_pointer(&count_a_run));
    return hold.run(member_state_func, machine.at(), function, update);
}

}

TEST_CASE("a state without motion runs only on a frame's first update and counts both")
{
    MachineHold hold(has_motion);
    RunningMachine machine(state_without_motion);
    CHECK(run(hold, machine, 100) == run_result);
    CHECK(machine.runs() == 2);
    CHECK(run(hold, machine, 101) != run_result);
    CHECK(machine.runs() == 3);
}

TEST_CASE("a state with motion runs on both updates of a frame")
{
    MachineHold hold(has_motion);
    RunningMachine machine(state_with_motion);
    CHECK(run(hold, machine, 100) == run_result);
    CHECK(run(hold, machine, 101) == run_result);
    CHECK(machine.runs() == 3);
}

TEST_CASE("a machine run while a screen is attached runs at once and counts a whole frame")
{
    MachineHold hold(has_motion);
    RunningMachine machine(state_without_motion);
    hold.count_runs_as_frames(true);
    CHECK(run(hold, machine, 101) == run_result);
    CHECK(machine.runs() == 3);
    hold.count_runs_as_frames(false);
    CHECK(run(hold, machine, 103) != run_result);
    CHECK(machine.runs() == 4);
}
