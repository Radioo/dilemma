#pragma once

#include <windows.h>

namespace dilemma::gravity_wars::information_rows {

[[nodiscard]] bool install(HMODULE libafp);
void start_frame();
void show_between_frames();

}
