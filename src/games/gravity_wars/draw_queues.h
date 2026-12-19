#pragma once

#include <cstdint>

namespace dilemma::gravity_wars::draw_queues {

[[nodiscard]] bool install();
void mark_before_draws();
void frame_displayed();
void rewind_to_mark();
void clear_text();
void remove_text(std::uintptr_t font, std::uint32_t first_vertex);
[[nodiscard]] std::uint32_t text_vertices(std::uintptr_t font);

}
