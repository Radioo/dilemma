#include "games/booth/menu_motion.h"

#include "games/booth/afp_interp.h"
#include "games/booth/afp_objects.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::booth::menu_motion {

namespace {

constexpr CodeSite title_frame_goto{0x5D75F, {0xFF, 0x15, 0x64, 0x25, 0x0C}};

namespace CTitleSceneParts {
constexpr std::int32_t looping = 1;
constexpr Field<std::int32_t> state{0x10};
constexpr Field<std::int32_t> loop_first_frame{0x24};
constexpr Field<std::int32_t> loop_frames{0x28};
}

namespace goto_argument {
constexpr Field<std::int32_t> clip{0x0};
constexpr Field<std::int32_t> frame{0x8};
}

safetyhook::MidHook g_title_frame_hook;

bool at_loop_end(std::uintptr_t parts, std::int32_t frame)
{
    return CTitleSceneParts::state.get(parts) == CTitleSceneParts::looping
        && frame + 1 >= CTitleSceneParts::loop_first_frame.get(parts) + CTitleSceneParts::loop_frames.get(parts);
}

void on_title_frame_goto(safetyhook::Context& ctx)
{
    const std::uintptr_t root_clip = afp_objects::object_of(goto_argument::clip.get(ctx.esp));
    afp_interp::layer_moved_by_game(root_clip, at_loop_end(ctx.esi, goto_argument::frame.get(ctx.esp)) ? 0 : 1);
}

}

void install()
{
    g_title_frame_hook = game::mid_hook_at(title_frame_goto, on_title_frame_goto);
}

}
