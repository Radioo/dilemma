#pragma once

#include <windows.h>

namespace dilemma::gravity_wars::second_song_update {

[[nodiscard]] bool install(HMODULE libafp);
void start_frame();
[[nodiscard]] bool run();

}
