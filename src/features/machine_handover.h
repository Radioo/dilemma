#pragma once

#include "core/memory.h"

#include <cstdint>

namespace dilemma::machine_handover {

struct Fields {
    Field<std::uintptr_t> pending;
    Field<std::uint8_t> sub_state_pending;
    Field<std::uintptr_t> current;
    Field<std::uintptr_t> previous;
    Field<std::int32_t> state_runs;
    Field<std::int32_t> sub_state_runs;
    Field<std::uintptr_t> owner;
    Field<std::uint8_t> enabled;
};

struct RunCounts {
    std::int32_t state;
    std::int32_t sub_state;

    friend bool operator==(const RunCounts&, const RunCounts&) = default;
};

struct RunOutcome {
    int result;
    bool own_switch;
};

inline constexpr Fields state_func{.pending{0x10},
    .sub_state_pending{0x1C},
    .current{0x4},
    .previous{0x8},
    .state_runs{0x20},
    .sub_state_runs{0x24},
    .owner{0x0},
    .enabled{0x1D}};
inline constexpr Fields member_state_func{.pending{0x20},
    .sub_state_pending{0x30},
    .current{0x8},
    .previous{0x10},
    .state_runs{0x34},
    .sub_state_runs{0x38},
    .owner{0x0},
    .enabled{0x31}};
inline constexpr std::uint64_t updates_after_handover = 2;

[[nodiscard]] bool frame_start(std::uint64_t update);
[[nodiscard]] std::uint64_t handover_update(std::uint64_t request_update);
[[nodiscard]] bool handover_waits(std::uint64_t requested, std::uint64_t due, std::uint64_t update);
[[nodiscard]] std::uint64_t next_frame_start_after(std::uint64_t update);
[[nodiscard]] bool later_in_same_frame(std::uint64_t changed, std::uint64_t update);

[[nodiscard]] RunCounts run_counts(const Fields& fields, std::uintptr_t machine);
void count_run_as_frame(const Fields& fields, std::uintptr_t machine, RunCounts before);
void count_held_run(const Fields& fields, std::uintptr_t machine);
void count_skipped_run(const Fields& fields, std::uintptr_t machine);
[[nodiscard]] bool handover_pending(const Fields& fields, std::uintptr_t machine);

void note_request(std::uintptr_t machine, std::uint64_t update);

[[nodiscard]] RunOutcome run_with_outcome(
    const Fields& fields, std::uintptr_t machine, std::uintptr_t function, std::uint64_t updates);

}
