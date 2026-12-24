#pragma once

#include <optional>

namespace dilemma::menu_countdown {

void see(int seconds);
void count_update();
[[nodiscard]] std::optional<int> seconds_left();

}
