#pragma once

#include <cstdint>

namespace dilemma::resumed_tasks {

enum class Turn {
    free,
    held,
    first
};

[[nodiscard]] std::uint64_t first_update(std::uint64_t resume_update);

void note_resume(std::int32_t task, std::uint64_t resume_update);

[[nodiscard]] Turn take_turn(std::int32_t task, std::uint64_t update);

}
