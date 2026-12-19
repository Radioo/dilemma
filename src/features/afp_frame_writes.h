#pragma once

#include "core/written_colors.h"

#include <windows.h>

#include <cstdint>

namespace dilemma::afp_frame_writes {

[[nodiscard]] bool install(HMODULE libafp);
void start_frame();
void start_drawing();
[[nodiscard]] WrittenColors::Choice color_of(std::uint32_t clip, PoseUse use);
void start_borrowing();
void put_back();

}
