#pragma once

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace dilemma::near_timing {

enum class Timing : std::size_t {
    fast,
    slow
};

inline constexpr std::size_t timings = 2;

void reset();
void record(std::int32_t offset);
[[nodiscard]] const std::array<int, timings>& counts();
[[nodiscard]] int total();
[[nodiscard]] std::optional<Timing> latest_within(std::chrono::steady_clock::duration window);

}
