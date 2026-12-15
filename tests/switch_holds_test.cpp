#include "features/switch_holds.h"

#include "core/memory.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cstdint>

namespace {

using dilemma::address_of;
using dilemma::machine_handover::member_state_func;
using dilemma::machine_handover::state_func;
using dilemma::switch_holds::SwitchHolds;

constexpr std::uintptr_t waiting = 0x1000;
constexpr std::uintptr_t closing = 0x2000;

struct Machine {
    std::array<std::uintptr_t, 16> words{};

    [[nodiscard]] std::uintptr_t at() { return address_of(words.data()); }
    [[nodiscard]] std::uintptr_t state() { return state_func.current.get(at()); }
};

void switch_itself(SwitchHolds& holds, Machine& machine, std::uint64_t update)
{
    state_func.current.set(machine.at(), waiting);
    holds.start_update(update);
    holds.before_run(machine.at());
    state_func.previous.set(machine.at(), waiting);
    state_func.current.set(machine.at(), closing);
    holds.after_own_switch(state_func, machine.at(), waiting, update);
}

}

TEST_CASE("a machine that switches itself on a frame's first update reads as its old state on the frame's last update")
{
    SwitchHolds holds;
    Machine machine;
    switch_itself(holds, machine, 100);
    CHECK(machine.state() == closing);
    holds.start_update(101);
    CHECK(machine.state() == waiting);
}

TEST_CASE("a held machine reads as its new state again once it runs on the frame's last update")
{
    SwitchHolds holds;
    Machine machine;
    switch_itself(holds, machine, 100);
    holds.start_update(101);
    holds.before_run(machine.at());
    CHECK(machine.state() == closing);
    holds.start_update(102);
    CHECK(machine.state() == closing);
}

TEST_CASE("a held machine that does not run on the frame's last update reads as its new state at the next frame start")
{
    SwitchHolds holds;
    Machine machine;
    switch_itself(holds, machine, 100);
    holds.start_update(101);
    holds.start_update(102);
    CHECK(machine.state() == closing);
}

TEST_CASE("a machine that switches itself on a frame's last update is not held")
{
    SwitchHolds holds;
    Machine machine;
    switch_itself(holds, machine, 101);
    holds.start_update(102);
    CHECK(machine.state() == closing);
}

TEST_CASE("a held machine whose state changed again is left alone")
{
    SwitchHolds holds;
    Machine machine;
    switch_itself(holds, machine, 100);
    state_func.current.set(machine.at(), 0x3000);
    holds.start_update(101);
    CHECK(machine.state() == 0x3000);
    holds.start_update(102);
    CHECK(machine.state() == 0x3000);
}

TEST_CASE("a member function machine is held at its own state field")
{
    SwitchHolds holds;
    Machine machine;
    member_state_func.current.set(machine.at(), waiting);
    holds.start_update(100);
    member_state_func.previous.set(machine.at(), waiting);
    member_state_func.current.set(machine.at(), closing);
    holds.after_own_switch(member_state_func, machine.at(), waiting, 100);
    holds.start_update(101);
    CHECK(member_state_func.current.get(machine.at()) == waiting);
    CHECK(state_func.current.get(machine.at()) == 0);
}

TEST_CASE("a held machine inside a freed block is forgotten and its memory is never written again")
{
    SwitchHolds holds;
    Machine machine;
    switch_itself(holds, machine, 100);
    holds.forget(machine.at(), sizeof(machine.words));
    holds.start_update(101);
    CHECK(machine.state() == closing);
    holds.start_update(102);
    CHECK(machine.state() == closing);
}

TEST_CASE("a freed block that ends before a held machine leaves the hold in place")
{
    SwitchHolds holds;
    Machine machine;
    switch_itself(holds, machine, 100);
    holds.forget(machine.at() - sizeof(machine.words), sizeof(machine.words));
    holds.start_update(101);
    CHECK(machine.state() == waiting);
}
