#pragma once

#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::network_pump {

struct Layout {
    CodeSite pump_call;
    game::CodePatch retry_wait;
    game::Global<std::uint8_t> enabled;
    game::Global<std::int32_t> connection_state;
    game::Global<std::uintptr_t> request_queue;
    game::Function<void(__cdecl*)()> connection_step;
    game::Function<void(__cdecl*)()> request_queue_step;
};

using UpdateCount = std::uint64_t (*)();

bool install(const Layout& layout, UpdateCount updates);

}
