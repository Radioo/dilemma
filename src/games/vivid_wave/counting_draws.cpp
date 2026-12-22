#include "games/vivid_wave/counting_draws.h"

#include "core/memory.h"
#include "features/drawn_counters.h"
#include "games/vivid_wave/code_hooks.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <array>
#include <cstdint>

namespace dilemma::vivid_wave::counting_draws {

namespace {

constexpr CodeSite alternating_text_drawn{0x3E9580, {0x40, 0x53, 0x48, 0x83, 0xEC}};
constexpr CodeSite campaign_drawn{0x492550, {0x40, 0x57, 0x48, 0x81, 0xEC}};
constexpr CodeSite light_pattern_step{0x616990, {0x40, 0x55, 0x56, 0x48, 0x83}};
constexpr std::uintptr_t plain_return = 0x42C0;
constexpr Field<std::int32_t> frames_of_text{0x8D4};
constexpr Field<std::int32_t> campaign_songs_told{0x70};
constexpr std::int32_t all_campaign_songs_told = 5;

std::int32_t tells_no_song(std::int32_t, std::int32_t)
{
    return all_campaign_songs_told;
}

void on_alternating_text_drawn(safetyhook::Context& ctx)
{
    drawn_counters::counts(ctx.rcx, frames_of_text, drawn_counters::repeats);
}

void on_campaign_drawn(safetyhook::Context& ctx)
{
    drawn_counters::counts(ctx.rcx, campaign_songs_told, tells_no_song);
}

void on_light_pattern_step(safetyhook::Context& ctx)
{
    if (drawn_counters::drawing_again()) {
        ctx.rip = game::address(plain_return);
    }
}

constexpr std::array hooks{
    CodeHook{alternating_text_drawn, on_alternating_text_drawn},
    CodeHook{campaign_drawn, on_campaign_drawn},
    CodeHook{light_pattern_step, on_light_pattern_step},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

}
