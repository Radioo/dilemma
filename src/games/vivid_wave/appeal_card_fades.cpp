#include "games/vivid_wave/appeal_card_fades.h"

#include "core/followed.h"
#include "core/memory.h"
#include "core/menu_poses.h"
#include "core/units.h"
#include "features/drawn_counters.h"
#include "games/vivid_wave/code_hooks.h"

#include <safetyhook.hpp>

#include <array>
#include <cstdint>

namespace dilemma::vivid_wave::appeal_card_fades {

namespace {

constexpr CodeSite page_percent_read{0x4EFC85, {0x44, 0x8B, 0x8E, 0xC4, 0xA0}};
constexpr CodeSite leaving_percent_read{0x4EFD0E, {0x44, 0x89, 0x84, 0x24, 0x10}};
constexpr Field<std::int32_t> entry_percent{0xA0C4};
constexpr Field<std::int32_t> frames_since_page_turn{0xA0C8};

bool g_second_update = false;
Followed g_page_frames;
Followed g_leaving_percent;

void on_page_percent_read(safetyhook::Context& ctx)
{
    drawn_counters::counts(ctx.rsi, entry_percent, drawn_counters::halfway);
    const std::int32_t frames = frames_since_page_turn.get(ctx.rsi);
    if (!g_second_update) {
        g_page_frames.now = frames;
    } else if (g_page_frames.last_step() != 0) {
        ctx.rax = static_cast<std::uint32_t>(menu_poses::turned_page_percent(static_cast<float>(frames) + units::half));
    }
}

void on_leaving_percent_read(safetyhook::Context& ctx)
{
    const auto percent = static_cast<std::int32_t>(ctx.r8);
    if (!g_second_update) {
        g_leaving_percent.now = percent;
    } else {
        ctx.r8 = static_cast<std::uint32_t>(percent + g_leaving_percent.last_step() / 2);
    }
}

constexpr std::array hooks{
    CodeHook{page_percent_read, on_page_percent_read},
    CodeHook{leaving_percent_read, on_leaving_percent_read},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

void start_frame()
{
    g_second_update = false;
    g_page_frames.start_frame();
    g_leaving_percent.start_frame();
}

void show_half_a_frame_ahead()
{
    g_second_update = true;
}

}
