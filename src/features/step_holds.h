#pragma once

#include <cstdint>
#include <unordered_map>

namespace dilemma::step_holds {

class StepHolds {
public:
    void changed(std::uintptr_t owner, std::uint64_t update);
    [[nodiscard]] bool held(std::uintptr_t owner, std::uint64_t update);

private:
    std::unordered_map<std::uintptr_t, std::uint64_t> m_changes;
};

}
