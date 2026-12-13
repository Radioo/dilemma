#pragma once

#include <windows.h>

#include <cstdint>

namespace dilemma::infinite_infection::result_rows {

bool install(HMODULE afputils);
void update(std::uintptr_t counts_panel);
void restore(std::uintptr_t counts_panel);

}
