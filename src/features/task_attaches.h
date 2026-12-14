#pragma once

#include <cstdint>
#include <unordered_map>

namespace dilemma::task_attaches {

enum class Dispatch {
    run,
    hold,
    attach
};

class TaskAttaches {
public:
    [[nodiscard]] Dispatch dispatch(std::uintptr_t task, bool created, std::uint64_t update);
    [[nodiscard]] bool held(std::uintptr_t task) const;

private:
    std::unordered_map<std::uintptr_t, std::uint64_t> m_attach_updates;
};

}
