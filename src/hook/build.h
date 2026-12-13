#pragma once

#include <cstdint>
#include <optional>

namespace dilemma {

enum class Build {
    booth,
    infinite_infection
};

[[nodiscard]] std::optional<Build> identify_build(std::uintptr_t soundvoltex);

}
