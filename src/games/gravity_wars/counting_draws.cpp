#include "games/gravity_wars/counting_draws.h"

#include "core/memory.h"
#include "features/drawn_counters.h"
#include "games/gravity_wars/edition_hooks.h"

#include <safetyhook.hpp>

#include <array>
#include <cstdint>

namespace dilemma::gravity_wars::counting_draws {

namespace {

constexpr PerEdition<CodeSite> alternating_text_drawn{
    .gravity_wars{0x73EE0, {0x51, 0x53, 0x56, 0x8B, 0x77}},
    .heavenly_haven{0x75950, {0x51, 0x53, 0x56, 0x8B, 0x77}},
};
constexpr PerEdition<Field<std::int32_t>> frames_of_text{
    .gravity_wars{0x880},
    .heavenly_haven{0x8C0},
};

void on_alternating_text_drawn(safetyhook::Context& ctx)
{
    drawn_counters::counts(ctx.edi, *frames_of_text, drawn_counters::repeats);
}

constexpr std::array hooks{EditionHook{alternating_text_drawn, on_alternating_text_drawn}};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return edition_hooks::install(hooks, g_hooks);
}

}
