#pragma once

#include <cstdint>

namespace dilemma::profile_settings {

void append(std::uintptr_t node_create, int request);
void read(std::uintptr_t search, std::uintptr_t node_refer, int response);
void remember();
void load_once_per_credit();
void start_credit();
void end_credit();

}
