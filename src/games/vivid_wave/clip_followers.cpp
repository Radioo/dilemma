#include "games/vivid_wave/clip_followers.h"

#include "core/memory.h"
#include "features/clip_sprites.h"
#include "games/vivid_wave/code_hooks.h"
#include "games/vivid_wave/sprite_layout.h"
#include "hook/game_module.h"
#include "hook/stack_values.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstdint>

namespace dilemma::vivid_wave::clip_followers {

namespace {

constexpr CodeSite place_on_clip{0x649E30, {0x48, 0x89, 0x5C, 0x24, 0x10}};
constexpr CodeSite place_shaped_on_clip{0x6466A0, {0x48, 0x89, 0x5C, 0x24, 0x10}};
constexpr CodeSite skill_placed_on_card{0x400996, {0x48, 0x8B, 0x06, 0x48, 0x8B}};
constexpr std::uintptr_t offset_y_on_stack = 0x28;
constexpr std::array<std::uintptr_t, 4> restyling_callers{0x5FC946, 0x5FC97A, 0x5FD9E8, 0x4555D9};

bool restyled_after(const safetyhook::Context& ctx)
{
    return std::ranges::contains(restyling_callers, game::stack_value<std::uintptr_t>(ctx, 0) - game::base());
}

void on_placed_on_clip(safetyhook::Context& ctx)
{
    if (ctx.rdx == 0) {
        return;
    }
    clip_sprites::record({.layer = sprite_layout::layer.get(ctx.rcx),
        .clip = sprite_layout::clip.get(ctx.rcx),
        .followed_clip = sprite_layout::clip_of_handle.get(ctx.rdx),
        .offset{static_cast<int>(ctx.r9), game::stack_value<int>(ctx, offset_y_on_stack)},
        .restyled_after = restyled_after(ctx)});
}

void on_skill_placed_on_card(safetyhook::Context& ctx)
{
    clip_sprites::record({.layer = sprite_layout::layer.get(ctx.rsi),
        .clip = sprite_layout::clip.get(ctx.rsi),
        .followed_clip = sprite_layout::clip_of_handle.get(ctx.rbx)});
}

constexpr std::array hooks{
    CodeHook{place_on_clip, on_placed_on_clip},
    CodeHook{place_shaped_on_clip, on_placed_on_clip},
    CodeHook{skill_placed_on_card, on_skill_placed_on_card},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

clip_sprites::Afp afp_of(HMODULE afp_core)
{
    return {.base = game::module_base(afp_core),
        .get_param = game::export_of<clip_sprites::GetParam>(afp_core, "XCd229cc000072"),
        .set_param = game::export_of<clip_sprites::SetParam>(afp_core, "XCd229cc000073"),
        .next_clip = game::export_of<clip_sprites::NextClip>(afp_core, "XCd229cc000069"),
        .set_position = game::export_of<clip_sprites::SetLayerValues>(afp_core, "XCd229cc00002e"),
        .set_color = game::export_of<clip_sprites::SetLayerColor>(afp_core, "XCd229cc000030")};
}

}

bool install(HMODULE afp_core)
{
    return clip_sprites::install(afp_of(afp_core)) && install_all(hooks, g_hooks);
}

}
