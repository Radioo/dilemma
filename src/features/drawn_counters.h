#pragma once

#include "core/memory.h"

#include <cstddef>
#include <cstdint>

namespace dilemma::drawn_counters {

using SecondDraw = std::int32_t (*)(std::int32_t before, std::int32_t after);

[[nodiscard]] std::int32_t repeats(std::int32_t before, std::int32_t after);
[[nodiscard]] std::int32_t halfway(std::int32_t before, std::int32_t after);

void start_frame();
void counts(std::uintptr_t object, Field<std::int32_t> counter, SecondDraw second_draw);
void draw_again();
[[nodiscard]] bool drawing_again();
void show_frame_again();
void forget_freed(std::uintptr_t block, std::size_t size);

}
