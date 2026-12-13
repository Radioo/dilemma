#include "games/booth/song_ticks.h"

#include "features/tick_units.h"
#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <cstdint>

namespace dilemma::booth::song_ticks {

namespace {

using namespace tick_units;

constexpr CodeSite vox_load{0x59860, {0x81, 0xEC, 0x3C, 0x04, 0x00}};
constexpr CodeSite visual_offset_store{0x55947, {0x89, 0x97, 0xAC, 0x00, 0x00}};
constexpr CodeSite demo_end_from_clip{0x4FF3E, {0x89, 0x8B, 0x80, 0x00, 0x00}};
constexpr CodeSite laser_warning_window{0x57601, {0x83, 0xC2, 0x78, 0x3B, 0xCA}};
constexpr std::uint32_t laser_warning_ticks = 120;
constexpr CodeSite laser_near_window{0x51102, {0x83, 0xF8, 0x88, 0x89, 0x44}};
constexpr CodeSite laser_end_window{0x5115A, {0x33, 0xC0, 0x2B, 0x5D, 0xCC}};
constexpr std::int32_t laser_length_from_frame = -0x34;
constexpr CodeSite laser_judge_end_window{0x518AC, {0x2B, 0xD1, 0x55, 0x89, 0x44}};
constexpr CodeSite bt_judge_offset{0x52F33, {0x8D, 0x51, 0x02, 0x89, 0x8C}};
constexpr CodeSite bt_expire_window{0x52DAE, {0x83, 0xFA, 0xEF, 0x7C, 0x74}};
constexpr CodeSite fx_relative_tick{0x5319D, {0x57, 0x8D, 0xBC, 0x30, 0x30}};
constexpr CodeSite fx_length_store{0x53D9F, {0x89, 0x48, 0x24, 0x0F, 0xBF}};
constexpr CodeSite fx_chain_window{0x53291, {0x83, 0xFD, 0x05, 0x7C, 0x7D}};
constexpr CodeSite laser_expected_position{0x51A2B, {0x0F, 0xB7, 0x46, 0x20, 0x0F}};
namespace laser_judge_tick_stack {
constexpr Field<std::int32_t> ticks_since_start{0x18};
constexpr Field<std::uint8_t> chain_step{0x24};
}

constexpr double ticks_per_minute = 7200.0;
constexpr double scroll_divisor = 57600.0;
constexpr double tilt_ticks_per_bar = 28800.0;
constexpr double spin_negative_ticks = -50400.0;
constexpr double spin_ticks = 21600.0;

constexpr std::array tick_constants{
    game::CodePatch{{0x55B88, {0x6A, 0x3C, 0x52, 0x50, 0xE8}}, {0x6A, 0x78, 0x52, 0x50, 0xE8}},
    game::CodePatch{{0x55BE3, {0x83, 0xC0, 0x05, 0x3B, 0xC8}}, {0x83, 0xC0, 0x09, 0x3B, 0xC8}},
    game::CodePatch{{0x55C0C, {0x98, 0x00, 0x00, 0x00, 0x0A}}, {0x98, 0x00, 0x00, 0x00, 0x14}},
    game::CodePatch{{0x55C13, {0x83, 0xC0, 0xFD, 0x3B, 0xC8}}, {0x83, 0xC0, 0xFA, 0x3B, 0xC8}},
    game::CodePatch{{0x5B181, {0x54, 0x02, 0x00, 0x00, 0x83}}, {0xA8, 0x04, 0x00, 0x00, 0x83}},
    game::CodePatch{{0x533E0, {0x54, 0x02, 0x00, 0x00, 0x41}}, {0xA8, 0x04, 0x00, 0x00, 0x41}},
    game::CodePatch{{0x5340F, {0xAC, 0xFD, 0xFF, 0xFF, 0x42}}, {0x58, 0xFB, 0xFF, 0xFF, 0x42}},
    game::CodePatch{{0x52EC3, {0x83, 0xE9, 0x03, 0x3B, 0xC2}}, {0x83, 0xE9, 0x06, 0x3B, 0xC2}},
    game::CodePatch{{0x52ED4, {0x83, 0xEA, 0x03, 0x2B, 0xE8}}, {0x83, 0xEA, 0x06, 0x2B, 0xE8}},
    game::CodePatch{{0x5158B, {0x56, 0x55, 0x55, 0x55, 0xF7}}, {0xAB, 0xAA, 0xAA, 0x2A, 0xF7}},
    game::CodePatch{{0x512DA, {0x05, 0x00, 0x00, 0x00, 0x8B}}, {0x0A, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x51837, {0x05, 0x00, 0x00, 0x00, 0x8B}}, {0x0A, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x51872, {0x05, 0x00, 0x00, 0x00, 0x8B}}, {0x0A, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x51B67, {0x05, 0x00, 0x00, 0x00, 0x8B}}, {0x0A, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x50D65, {0x83, 0xE1, 0x05, 0x89, 0x4E}}, {0x83, 0xE1, 0x0A, 0x89, 0x4E}},
    game::CodePatch{{0x50D90, {0x83, 0xE1, 0x05, 0x89, 0x4E}}, {0x83, 0xE1, 0x0A, 0x89, 0x4E}},
    game::CodePatch{{0x59376, {0x83, 0xF9, 0x05, 0x0F, 0x8F}}, {0x83, 0xF9, 0x0B, 0x0F, 0x8F}},
    game::CodePatch{{0x58FD2, {0x83, 0xFA, 0x05, 0x0F, 0x8F}}, {0x83, 0xFA, 0x0B, 0x0F, 0x8F}},
    game::CodePatch{{0x59038, {0xB9, 0xF6, 0xFF, 0xFF, 0xFF}}, {0xB9, 0xEC, 0xFF, 0xFF, 0xFF}},
    game::CodePatch{{0x57561, {0xC1, 0xFA, 0x05, 0x8B, 0xC2}}, {0xC1, 0xFA, 0x06, 0x8B, 0xC2}},
    game::CodePatch{{0x4F820, {0x68, 0x60, 0x09, 0x00, 0x00}}, {0x68, 0xC0, 0x12, 0x00, 0x00}},
    game::CodePatch{{0x5BC73, {0x0A, 0x00, 0x00, 0x00, 0x8B}}, {0x14, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x57833, {0x83, 0xC0, 0x0F, 0x3B, 0xF8}}, {0x83, 0xC0, 0x1E, 0x3B, 0xF8}},
    game::CodePatch{{0x5793F, {0x83, 0xC2, 0x0F, 0x3B, 0xFA}}, {0x83, 0xC2, 0x1E, 0x3B, 0xFA}},
};

constexpr std::array tick_operands{
    game::ConstantOperand{{0x5B0EE, {0x05, 0x38, 0xFA, 0x0D, 0x10}}, &ticks_per_minute},
    game::ConstantOperand{{0x51FD0, {0x35, 0x28, 0xFD, 0x0D, 0x10}}, &scroll_divisor},
    game::ConstantOperand{{0x520E0, {0x35, 0x28, 0xFD, 0x0D, 0x10}}, &scroll_divisor},
    game::ConstantOperand{{0x5336D, {0x35, 0x28, 0xFD, 0x0D, 0x10}}, &scroll_divisor},
    game::ConstantOperand{{0x53500, {0x35, 0x28, 0xFD, 0x0D, 0x10}}, &scroll_divisor},
    game::ConstantOperand{{0x593B4, {0x05, 0xD0, 0xFB, 0x0D, 0x10}}, &tilt_ticks_per_bar},
    game::ConstantOperand{{0x5902B, {0x05, 0x28, 0xFC, 0x0D, 0x10}}, &spin_negative_ticks},
    game::ConstantOperand{{0x5904B, {0x05, 0x20, 0xFC, 0x0D, 0x10}}, &spin_ticks},
};

bool g_installed = false;
safetyhook::InlineHook g_vox_load_hook;
safetyhook::MidHook g_visual_offset_hook;
safetyhook::MidHook g_demo_end_hook;
safetyhook::MidHook g_laser_warning_hook;
safetyhook::MidHook g_laser_near_hook;
safetyhook::MidHook g_laser_end_hook;
safetyhook::MidHook g_laser_judge_end_hook;
safetyhook::MidHook g_bt_offset_hook;
safetyhook::MidHook g_bt_expire_hook;
safetyhook::MidHook g_fx_relative_hook;
safetyhook::MidHook g_fx_length_hook;
safetyhook::MidHook g_fx_chain_hook;
safetyhook::MidHook g_laser_expected_hook;
std::int32_t g_fx_relative_ticks = 0;

char __stdcall hooked_vox_load(std::uintptr_t chart, std::uintptr_t path)
{
    const char loaded = g_vox_load_hook.stdcall<char>(chart, path);
    double_chart(chart);
    return loaded;
}

void on_visual_offset_store(safetyhook::Context& ctx)
{
    ctx.edx = doubled_register(ctx.edx);
}

void on_demo_end_from_clip(safetyhook::Context& ctx)
{
    ctx.ecx = doubled_register(ctx.ecx);
}

void on_laser_warning_window(safetyhook::Context& ctx)
{
    ctx.edx += laser_warning_ticks;
}

void on_laser_near_window(safetyhook::Context& ctx)
{
    ctx.eax = stock_ticks_register(ctx.eax);
}

void on_laser_end_window(safetyhook::Context& ctx)
{
    ctx.ebx = stock_ticks_after_subtracting(ctx.ebx, read<std::int32_t>(ctx.ebp + laser_length_from_frame));
}

void on_laser_judge_end_window(safetyhook::Context& ctx)
{
    ctx.edx = stock_ticks_after_subtracting(ctx.edx, static_cast<std::int32_t>(ctx.ecx));
}

void on_bt_judge_offset(safetyhook::Context& ctx)
{
    ctx.ecx = stock_ticks_register(ctx.ecx);
}

void on_bt_expire_window(safetyhook::Context& ctx)
{
    ctx.edx = stock_ticks_register(ctx.edx);
}

void on_fx_relative_tick(safetyhook::Context& ctx)
{
    g_fx_relative_ticks = static_cast<std::int32_t>(ctx.ebp);
    ctx.ebp = stock_ticks_register(ctx.ebp);
}

void on_laser_expected_position(safetyhook::Context& ctx)
{
    if (laser_judge_tick_stack::chain_step.get(ctx.esp) == 0) {
        return;
    }
    const std::int32_t ticks = laser_judge_tick_stack::ticks_since_start.get(ctx.esp);
    laser_judge_tick_stack::ticks_since_start.set(ctx.esp, doubled(stock_ticks_of_crossing(ticks)));
}

void on_fx_chain_window(safetyhook::Context& ctx)
{
    ctx.ebp = static_cast<std::uint32_t>(stock_ticks_of_crossing(g_fx_relative_ticks));
}

void on_fx_length_store(safetyhook::Context& ctx)
{
    ctx.ecx = stock_ticks_register(ctx.ecx);
}

bool all_sites_match()
{
    for (const game::CodePatch& patch : tick_constants) {
        if (!game::matches(patch.site)) {
            return false;
        }
    }
    const auto operand_matches = [](const game::ConstantOperand& operand) { return game::matches(operand.site); };
    const auto site_matches = [](const CodeSite* site) { return game::matches(*site); };
    const std::array sites{&vox_load, &visual_offset_store, &demo_end_from_clip, &laser_warning_window,
        &laser_near_window, &laser_end_window, &laser_judge_end_window, &bt_judge_offset, &bt_expire_window,
        &fx_relative_tick, &fx_length_store, &fx_chain_window, &laser_expected_position};
    return std::ranges::all_of(tick_operands, operand_matches) && std::ranges::all_of(sites, site_matches);
}

}

double ticks_per_second()
{
    return g_installed ? tick_units::native_ticks_per_second : tick_units::stock_ticks_per_second;
}

bool install()
{
    if (!all_sites_match()) {
        return false;
    }
    g_installed = true;
    game::patch_all(tick_constants);
    game::patch_all(tick_operands);
    g_vox_load_hook = game::inline_hook_at(vox_load, &hooked_vox_load);
    g_visual_offset_hook = game::mid_hook_at(visual_offset_store, on_visual_offset_store);
    g_demo_end_hook = game::mid_hook_at(demo_end_from_clip, on_demo_end_from_clip);
    g_laser_warning_hook = game::mid_hook_at(laser_warning_window, on_laser_warning_window);
    g_laser_near_hook = game::mid_hook_at(laser_near_window, on_laser_near_window);
    g_laser_end_hook = game::mid_hook_at(laser_end_window, on_laser_end_window);
    g_laser_judge_end_hook = game::mid_hook_at(laser_judge_end_window, on_laser_judge_end_window);
    g_bt_offset_hook = game::mid_hook_at(bt_judge_offset, on_bt_judge_offset);
    g_bt_expire_hook = game::mid_hook_at(bt_expire_window, on_bt_expire_window);
    g_fx_relative_hook = game::mid_hook_at(fx_relative_tick, on_fx_relative_tick);
    g_fx_length_hook = game::mid_hook_at(fx_length_store, on_fx_length_store);
    g_fx_chain_hook = game::mid_hook_at(fx_chain_window, on_fx_chain_window);
    g_laser_expected_hook = game::mid_hook_at(laser_expected_position, on_laser_expected_position);
    return g_vox_load_hook && g_visual_offset_hook && g_demo_end_hook && g_laser_warning_hook && g_laser_near_hook
        && g_laser_end_hook && g_laser_judge_end_hook && g_bt_offset_hook && g_bt_expire_hook && g_fx_relative_hook
        && g_fx_length_hook && g_fx_chain_hook && g_laser_expected_hook;
}

}
