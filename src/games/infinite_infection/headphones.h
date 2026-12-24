#pragma once

namespace dilemma::infinite_infection::headphones {

[[nodiscard]] bool matches_build();
[[nodiscard]] bool plugged_in();
[[nodiscard]] int level();
void set_level(int level);

}
