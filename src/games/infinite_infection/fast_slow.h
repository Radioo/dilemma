#pragma once

#include <windows.h>

#include <cstdint>

namespace dilemma::infinite_infection::fast_slow {

bool install(HMODULE afputils);
void show_latest_near(std::uintptr_t hud);

}
