#pragma once

#include "features/machine_handover.h"

#include <cstddef>
#include <cstdint>
#include <mutex>
#include <unordered_map>

namespace dilemma::switch_holds {

class SwitchHolds {
public:
    void start_update(std::uint64_t update);
    void before_run(std::uintptr_t machine);
    void forget(std::uintptr_t block, std::size_t size);
    void after_own_switch(const machine_handover::Fields& fields, std::uintptr_t machine, std::uintptr_t state_before,
        std::uint64_t update);

private:
    struct Hold {
        const machine_handover::Fields* fields;
        std::uintptr_t from;
        std::uintptr_t to;
        bool hidden;
    };

    void show_held_switches();
    void hide_new_switches();

    std::mutex m_mutex;
    std::unordered_map<std::uintptr_t, Hold> m_holds;
};

}
