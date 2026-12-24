#pragma once

#include <cstdint>

namespace dilemma::keypad_taps {

void install(std::uintptr_t get_status_import);
void tap(int key);

}
