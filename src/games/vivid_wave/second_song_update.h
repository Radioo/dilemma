#pragma once

#include <windows.h>

namespace dilemma::vivid_wave::second_song_update {

[[nodiscard]] bool install(HMODULE afp_core);
void start_frame();
[[nodiscard]] bool run();

}
