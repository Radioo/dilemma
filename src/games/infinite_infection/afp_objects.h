#pragma once

#include <windows.h>

#include <optional>
#include <vector>

namespace dilemma::infinite_infection::afp_objects {

bool install(HMODULE libafp);
[[nodiscard]] bool valid(int clip);
[[nodiscard]] std::optional<int> parent(int clip);
[[nodiscard]] std::vector<int> timeline_children(int clip);
[[nodiscard]] std::optional<int> character_of(int clip);
bool show_character_of(int clip, int source);

}
