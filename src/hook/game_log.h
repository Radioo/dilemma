#pragma once

#include <cstdint>
#include <string>

namespace dilemma::game_log {

void attach(std::uintptr_t log_body_misc_import);
void on_game_thread();
void write(const std::string& line);

}
