#include "games/booth/console_fade.h"

#include "core/memory.h"
#include "core/vertex_colors.h"
#include "features/machine_handover.h"
#include "games/booth/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::booth::console_fade {

namespace {

constexpr CodeSite result_fade{0x62130, {0x51, 0x8B, 0x81, 0x74, 0x03}};
constexpr Field<std::uintptr_t> result_console{0x374};
constexpr Field<std::uintptr_t> console_sprite{0x40};
constexpr Field<std::uint32_t> sprite_quads{0x14};
constexpr Field<std::uintptr_t> sprite_vertices{0x18};

safetyhook::InlineHook g_fade_hook;

std::uintptr_t console_vertices(std::uintptr_t result)
{
    const std::uintptr_t console = result_console.get(result);
    const std::uintptr_t sprite = console == 0 ? 0 : console_sprite.get(console);
    return sprite == 0 || sprite_quads.get(sprite) == 0 ? 0 : sprite_vertices.get(sprite);
}

void __fastcall hooked_fade(std::uintptr_t result)
{
    const std::uintptr_t vertices = console_vertices(result);
    if (vertices == 0 || machine_handover::frame_start(frame_loop::updates())) {
        g_fade_hook.fastcall<void>(result);
        return;
    }
    const QuadColors colors = QuadColors::of(vertices);
    g_fade_hook.fastcall<void>(result);
    colors.put_back_with_new_alpha(vertices);
}

}

bool install()
{
    if (!game::matches(result_fade)) {
        return false;
    }
    g_fade_hook = game::inline_hook_at(result_fade, &hooked_fade);
    return static_cast<bool>(g_fade_hook);
}

}
