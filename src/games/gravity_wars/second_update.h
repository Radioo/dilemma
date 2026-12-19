#pragma once

#include <windows.h>

#include <cstdint>

namespace dilemma::gravity_wars::second_update {

enum class GameWork : std::uint8_t {
    runs,
    waits_for_next_frame,
};

[[nodiscard]] bool install(HMODULE libafp);
void start_frame();
void frame_moved(std::uintptr_t screens);
void frame_displayed(std::uintptr_t screens);
[[nodiscard]] bool keeps_frame_on_screen();
[[nodiscard]] GameWork move();
[[nodiscard]] GameWork draw();
[[nodiscard]] GameWork after_display();

}
