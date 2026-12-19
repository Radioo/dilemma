#pragma once

#include "games/gravity_wars/field_pose.h"

#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::menu_motion {

[[nodiscard]] bool install();
void start_frame();
void slide(const FieldPose& pose);
void forget_freed(std::uintptr_t block, std::size_t size);
void show_half_a_frame_ahead();
void show_frame_again();
[[nodiscard]] bool replaying();

}
