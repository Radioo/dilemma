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

enum class Grade : std::size_t {
    near_hit,
    critical,
    exact
};

struct Judgement {
    Grade grade = Grade::near_hit;
    std::int32_t offset = 0;

    [[nodiscard]] Timing timing() const { return offset < 0 ? Timing::fast : Timing::slow; }

    bool operator==(const Judgement&) const = default;
};

inline constexpr std::size_t timings = 2;

void reset();
void record(std::int32_t offset);
void record_critical(std::int32_t offset);
[[nodiscard]] const std::array<int, timings>& counts();
[[nodiscard]] int total();
[[nodiscard]] std::optional<Judgement> latest_within(
    std::chrono::steady_clock::duration window, Grade widest = Grade::near_hit);

}
