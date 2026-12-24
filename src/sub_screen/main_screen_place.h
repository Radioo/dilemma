#pragma once

#include "sub_screen/movie.h"
#include "sub_screen/window.h"

namespace dilemma::sub_screen {

enum class Turn {
    none,
    quarter,
    half,
    three_quarters
};

struct MainScreen {
    WindowArea area;
    Turn turn = Turn::none;
};

[[nodiscard]] Point panel_point(const MainScreen& screen, const Point& touched);

}
