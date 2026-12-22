#pragma once

#include <cstdint>
#include <optional>

namespace dilemma {

enum class Build {
    booth,
    infinite_infection,
    gravity_wars,
    heavenly_haven,
    vivid_wave
};

[[nodiscard]] std::uint32_t time_date_stamp(std::uintptr_t module);
[[nodiscard]] std::optional<Build> identify_build(std::uintptr_t soundvoltex);

}
