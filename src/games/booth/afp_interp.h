#pragma once

#include <windows.h>

namespace dilemma::booth::afp_interp {

struct GameStep {
    float alpha = 1.0f;
};

bool install(HMODULE libafp_module);
void expect_game_step(const GameStep& step);
void finish_game_step();

}
