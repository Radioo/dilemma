#include "features/switch_holds.h"

#include <iterator>

namespace dilemma::switch_holds {

namespace {

bool shows(
    const machine_handover::Fields& fields, std::uintptr_t machine, std::uintptr_t current, std::uintptr_t previous)
{
    return fields.current.get(machine) == current && fields.previous.get(machine) == previous;
}

}

void SwitchHolds::start_update(std::uint64_t update)
{
    const std::scoped_lock lock(m_mutex);
    if (machine_handover::frame_start(update)) {
        show_held_switches();
        return;
    }
    hide_new_switches();
}

void SwitchHolds::before_run(std::uintptr_t machine)
{
    const std::scoped_lock lock(m_mutex);
    const auto entry = m_holds.find(machine);
    if (entry == m_holds.end()) {
        return;
    }
    const Hold& hold = entry->second;
    if (hold.hidden && shows(*hold.fields, machine, hold.from, hold.from)) {
        hold.fields->current.set(machine, hold.to);
    }
    m_holds.erase(entry);
}

void SwitchHolds::forget(std::uintptr_t block, std::size_t size)
{
    const std::scoped_lock lock(m_mutex);
    std::erase_if(m_holds, [block, size](const auto& entry) { return entry.first - block < size; });
}

void SwitchHolds::after_own_switch(
    const machine_handover::Fields& fields, std::uintptr_t machine, std::uintptr_t state_before, std::uint64_t update)
{
    const std::scoped_lock lock(m_mutex);
    const std::uintptr_t state = fields.current.get(machine);
    if (!machine_handover::frame_start(update) || state == state_before
        || fields.previous.get(machine) != state_before) {
        return;
    }
    m_holds[machine] = {&fields, state_before, state, false};
}

void SwitchHolds::show_held_switches()
{
    for (const auto& [machine, hold] : m_holds) {
        if (hold.hidden && shows(*hold.fields, machine, hold.from, hold.from)) {
            hold.fields->current.set(machine, hold.to);
        }
    }
    m_holds.clear();
}

void SwitchHolds::hide_new_switches()
{
    for (auto entry = m_holds.begin(); entry != m_holds.end();) {
        auto& [machine, hold] = *entry;
        if (hold.hidden || !shows(*hold.fields, machine, hold.to, hold.from)) {
            entry = m_holds.erase(entry);
            continue;
        }
        hold.fields->current.set(machine, hold.from);
        hold.hidden = true;
        entry = std::next(entry);
    }
}

}
