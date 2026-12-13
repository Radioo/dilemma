#pragma once

#include "core/memory.h"

#include <cstdint>

namespace dilemma::machine_handover {

struct Fields {
    Field<std::uintptr_t> pending;
    Field<std::uint8_t> sub_state_pending;
};

inline constexpr Fields state_func{.pending{0x10}, .sub_state_pending{0x1C}};
inline constexpr Fields member_state_func{.pending{0x20}, .sub_state_pending{0x30}};
inline constexpr std::uint64_t updates_after_handover = 2;

[[nodiscard]] bool frame_start(std::uint64_t update);
[[nodiscard]] std::uint64_t handover_update(std::uint64_t request_update);
[[nodiscard]] bool handover_waits(std::uint64_t requested, std::uint64_t due, std::uint64_t update);
[[nodiscard]] std::uint64_t next_frame_start_after(std::uint64_t update);

void note_request(std::uintptr_t machine, std::uint64_t update);

int run(const Fields& fields, std::uintptr_t machine, std::uintptr_t function, std::uint64_t updates);

}
