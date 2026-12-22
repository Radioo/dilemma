#pragma once

#include <windows.h>

#include <cstdint>

namespace dilemma::vivid_wave::second_update {

[[nodiscard]] bool install(HMODULE afp_core);
void start_frame();
void frame_moved();
void frame_displayed(std::uintptr_t screens);
void move();
[[nodiscard]] bool draws();
void after_display();

}
