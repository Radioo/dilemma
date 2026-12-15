#include "games/infinite_infection/menu_glides.h"

#include "features/machine_handover.h"
#include "games/infinite_infection/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace dilemma::infinite_infection::menu_glides {

namespace {

const float wheel_pad_gain_per_update = static_cast<float>(1.0 - std::sqrt(0.7));
const double appeal_card_gain_per_update = 1.0 - std::sqrt(0.7);
const double appeal_card_keep_per_update = std::sqrt(0.7);
const double info_list_divisor_per_update = 1.0 / (1.0 - std::sqrt(5.0 / 6.0));
constexpr double info_list_step_limit_per_update = 40.0;
constexpr float info_list_step_up_per_update = 40.0F;
constexpr float info_list_step_down_per_update = -40.0F;
constexpr double store_panel_sway_per_update = 0.10000000149011612 / 2.0;
constexpr double store_panel_glow_per_update = 0.4000000059604645 / 2.0;
constexpr double announcement_keep_exponent_per_update = 1.0 / 120.0;

constexpr std::array gain_operands{
    game::ConstantOperand{{0x461BD, {0x05, 0xC8, 0x80, 0x15, 0x10}}, &wheel_pad_gain_per_update},
    game::ConstantOperand{{0x6F192, {0x05, 0x10, 0x81, 0x15, 0x10}}, &appeal_card_gain_per_update},
    game::ConstantOperand{{0x6F1A0, {0x05, 0xC8, 0x82, 0x15, 0x10}}, &appeal_card_keep_per_update},
    game::ConstantOperand{{0x3AABC, {0x35, 0x60, 0x82, 0x15, 0x10}}, &info_list_divisor_per_update},
    game::ConstantOperand{{0x3AACA, {0x15, 0xF0, 0x85, 0x15, 0x10}}, &info_list_step_limit_per_update},
    game::ConstantOperand{{0x3AAD9, {0x05, 0x60, 0x7F, 0x15, 0x10}}, &info_list_step_up_per_update},
    game::ConstantOperand{{0x3AAE9, {0x05, 0xE8, 0x85, 0x15, 0x10}}, &info_list_step_down_per_update},
    game::ConstantOperand{{0x2FB8B, {0x0D, 0x88, 0x83, 0x15, 0x10}}, &store_panel_sway_per_update},
    game::ConstantOperand{{0x2FC99, {0x0D, 0x08, 0x84, 0x15, 0x10}}, &store_panel_glow_per_update},
    game::ConstantOperand{{0x25CDA, {0x05, 0x30, 0x84, 0x15, 0x10}}, &announcement_keep_exponent_per_update},
};

constexpr std::array announcement_frames{
    game::CodePatch{{0x25C5F, {0xC1, 0xFA, 0x05, 0x8B, 0xFA}}, {0xC1, 0xFA, 0x06, 0x8B, 0xFA}},
    game::CodePatch{{0x25CB0, {0x2C, 0x01, 0x00, 0x00, 0xF7}}, {0x58, 0x02, 0x00, 0x00, 0xF7}},
    game::CodePatch{{0x25CBB, {0xF0, 0x00, 0x00, 0x00, 0x83}}, {0xE0, 0x01, 0x00, 0x00, 0x83}},
    game::CodePatch{{0x25CBF, {0x83, 0xFA, 0x3C, 0x7E, 0x07}}, {0x83, 0xFA, 0x78, 0x7E, 0x07}},
    game::CodePatch{{0x25CC5, {0x3C, 0x00, 0x00, 0x00, 0xEB}}, {0x78, 0x00, 0x00, 0x00, 0xEB}},
};

constexpr game::CodePatch name_glide_length{{0x7D3B9, {0x07, 0x00, 0x00, 0x00, 0xC7}}, {0x0E, 0x00, 0x00, 0x00, 0xC7}};

constexpr CodeSite wheel_pad_snap{0x4525E, {0xDD, 0xDA, 0xDD, 0xD8, 0xDD}};
constexpr std::uintptr_t wheel_pad_glide = 0x4526B;
constexpr CodeSite appeal_card_snap{0x6F1E7, {0xD9, 0xCA, 0xD9, 0x9F, 0xC0}};
constexpr std::uintptr_t appeal_card_glide = 0x6F1F1;
constexpr CodeSite name_glide_settles{0x7D2E6, {0x8B, 0x56, 0xF8, 0x01, 0x15}};
constexpr std::uintptr_t next_name_glide = 0x7D313;

safetyhook::MidHook g_wheel_pad_snap_hook;
safetyhook::MidHook g_appeal_card_snap_hook;
safetyhook::MidHook g_name_glide_settles_hook;

bool second_update()
{
    return !machine_handover::frame_start(frame_loop::updates());
}

void on_wheel_pad_snap(safetyhook::Context& ctx)
{
    if (second_update()) {
        ctx.eip = game::address(wheel_pad_glide);
    }
}

void on_appeal_card_snap(safetyhook::Context& ctx)
{
    if (second_update()) {
        ctx.eip = game::address(appeal_card_glide);
    }
}

void on_name_glide_settles(safetyhook::Context& ctx)
{
    if (!second_update()) {
        ctx.eip = game::address(next_name_glide);
    }
}

}

bool install()
{
    if (!std::ranges::all_of(gain_operands, [](const game::ConstantOperand& op) { return game::matches(op.site); })
        || !std::ranges::all_of(
            announcement_frames, [](const game::CodePatch& patch) { return game::matches(patch.site); })
        || !game::matches(name_glide_length.site) || !game::matches(wheel_pad_snap) || !game::matches(appeal_card_snap)
        || !game::matches(name_glide_settles)) {
        return false;
    }
    game::patch_all(gain_operands);
    game::patch_all(announcement_frames);
    game::patch_code(name_glide_length.site, name_glide_length.replacement);
    g_wheel_pad_snap_hook = game::mid_hook_at(wheel_pad_snap, on_wheel_pad_snap);
    g_appeal_card_snap_hook = game::mid_hook_at(appeal_card_snap, on_appeal_card_snap);
    g_name_glide_settles_hook = game::mid_hook_at(name_glide_settles, on_name_glide_settles);
    return g_wheel_pad_snap_hook && g_appeal_card_snap_hook && g_name_glide_settles_hook;
}

}
