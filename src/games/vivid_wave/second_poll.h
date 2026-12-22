#pragma once

#include <cstdint>

namespace dilemma::vivid_wave::second_poll {

struct Edges {
    std::uint32_t pressed = 0;
    std::uint32_t released = 0;
};

[[nodiscard]] Edges read_inputs(std::uintptr_t play);
void undo_before_next_poll();

}
