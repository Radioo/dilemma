#pragma once

namespace dilemma::booth::headphones {

bool install();
[[nodiscard]] bool plugged_in();
[[nodiscard]] int level();
void set_level(int level);

}
