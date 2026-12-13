#include "games/booth/menu_motion.h"

#include "games/booth/afp_interp.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::booth::menu_motion {

namespace {

constexpr CodeSite title_frame_goto{0x5D75F, {0xFF, 0x15, 0x64, 0x25, 0x0C}};
constexpr CodeSite title_frame_goto_done{0x5D765, {0x8B, 0x56, 0x08, 0x8B, 0x42}};

namespace CTitleSceneParts {
constexpr std::int32_t looping = 1;
constexpr Field<std::int32_t> state{0x10};
constexpr Field<std::int32_t> elapsed_ms{0x20};
constexpr Field<std::int32_t> state_start_ms{0x2C};
}
constexpr std::int32_t title_frames_per_second = 60;
constexpr std::int32_t ms_per_second = 1000;

safetyhook::MidHook g_title_frame_hook;
safetyhook::MidHook g_title_frame_done_hook;

float title_frame_fraction(std::uintptr_t parts)
{
    const std::int32_t elapsed = CTitleSceneParts::elapsed_ms.get(parts);
    const std::int32_t playing = CTitleSceneParts::state.get(parts) == CTitleSceneParts::looping
        ? elapsed
        : elapsed - CTitleSceneParts::state_start_ms.get(parts);
    const std::int32_t scaled = playing * title_frames_per_second;
    return static_cast<float>(scaled % ms_per_second) / static_cast<float>(ms_per_second);
}

void on_title_frame_goto(safetyhook::Context& ctx)
{
    afp_interp::expect_game_step({.alpha = title_frame_fraction(ctx.esi)});
}

void on_title_frame_goto_done(safetyhook::Context&)
{
    afp_interp::finish_game_step();
}

}

void install()
{
    g_title_frame_hook = game::mid_hook_at(title_frame_goto, on_title_frame_goto);
    g_title_frame_done_hook = game::mid_hook_at(title_frame_goto_done, on_title_frame_goto_done);
}

}
