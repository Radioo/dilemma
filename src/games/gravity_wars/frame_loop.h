#pragma once

#include <windows.h>

#include <cstdint>

namespace dilemma::gravity_wars::frame_loop {

bool install(HMODULE libafp);
[[nodiscard]] std::uint64_t updates();

}
