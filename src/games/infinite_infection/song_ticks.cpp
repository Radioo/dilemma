#include "games/infinite_infection/song_ticks.h"

#include "features/frame_branch.h"
#include "features/tick_units.h"
#include "hook/game_module.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <optional>
#include <utility>

namespace dilemma::infinite_infection::song_ticks {

namespace {

using namespace tick_units;
using frame_branch::Branch;
using frame_branch::Ctx;

constexpr CodeSite chart_load{0x91C50, {0x6A, 0xFF, 0x68, 0x7B, 0xC9}};
constexpr CodeSite draw_adjust_whole{0x89CC0, {0xDB, 0x44, 0x24, 0x04, 0x8B}};
constexpr CodeSite old_chart_bar_line{0x9419F, {0xE8, 0x1C, 0x25, 0xFF, 0xFF}};
constexpr CodeSite laser_look_ahead_store{0x94416, {0x89, 0x86, 0x1C, 0x01, 0x00}};
constexpr CodeSite laser_near_window{0x82A63, {0x83, 0xF8, 0x88, 0x89, 0x44}};
constexpr CodeSite laser_end_window{0x82ABB, {0x33, 0xC9, 0x2B, 0x5D, 0xCC}};
constexpr std::int32_t laser_length_from_frame = -0x34;
constexpr CodeSite laser_judge_end_window{0x831F4, {0x2B, 0xD1, 0x57, 0x89, 0x44}};
constexpr CodeSite laser_expected_position{0x833BA, {0x0F, 0xB7, 0x46, 0x20, 0x0F}};
namespace laser_judge_tick_stack {
constexpr Field<std::int32_t> ticks_since_start{0x1C};
constexpr Field<std::uint8_t> chain_step{0x2C};
}
constexpr CodeSite bt_judge_offset{0x85274, {0xF6, 0x05, 0x38, 0x2F, 0xBD}};
constexpr CodeSite fx_judge_offset{0x85991, {0x83, 0xFD, 0xF2, 0x0F, 0x8C}};
constexpr CodeSite bt_hold_chain{0x85543, {0x83, 0xFD, 0x05, 0x7C, 0x36}};
constexpr std::uintptr_t bt_hold_chain_step = 0x8554D;
constexpr std::uintptr_t bt_hold_chain_skip = 0x8557E;
constexpr Field<std::int32_t> bt_hold_length{0x30};
constexpr CodeSite fx_hold_chain{0x85879, {0x83, 0xFB, 0x05, 0x7C, 0x7B}};
constexpr std::uintptr_t fx_hold_chain_step = 0x85883;
constexpr std::uintptr_t fx_hold_chain_skip = 0x858F9;
constexpr Field<std::int32_t> fx_hold_length{0x24};
constexpr std::int32_t chain_step_first_tick = 5;
constexpr CodeSite laser_warning_window{0x8D6F6, {0x83, 0xC2, 0x78, 0x3B, 0xCA}};
constexpr std::uint32_t laser_warning_ticks = 120;
constexpr CodeSite spin_start_behind{0x8FF87, {0x49, 0x89, 0x8E, 0x64, 0x01}};
constexpr CodeSite swing_start_behind{0x90263, {0x49, 0x89, 0x8E, 0x64, 0x01}};
constexpr CodeSite demo_end_from_clip{0x8193C, {0x89, 0x8B, 0x8C, 0x00, 0x00}};
constexpr CodeSite demo_fade_window{0x815F9, {0x39, 0x88, 0xFC, 0x00, 0x00}};
constexpr std::uint32_t demo_fade_ticks = 90;
constexpr CodeSite sync_record_tick{0x96D00, {0x89, 0x82, 0x3C, 0x93, 0x18}};

constexpr double ticks_per_minute = 7200.0;
constexpr double scroll_divisor = 57600.0;
constexpr double spin_ticks = 21600.0;
constexpr double spin_short_negative_ticks = -14400.0;
constexpr double spin_negative_ticks = -50400.0;
constexpr double spin_long_ticks = 86400.0;
constexpr double adjust_line_ticks = 240.0;

constexpr std::array tick_constants{
    game::CodePatch{{0x89BDE, {0x83, 0xC1, 0x03, 0x3B, 0xC1}}, {0x83, 0xC1, 0x05, 0x3B, 0xC1}},
    game::CodePatch{{0x89C0E, {0x00, 0x3C, 0x7D, 0x0D, 0x8B}}, {0x00, 0x78, 0x7D, 0x0D, 0x8B}},
    game::CodePatch{{0x89C18, {0x83, 0xEA, 0x02, 0x3B, 0xC2}}, {0x83, 0xEA, 0x04, 0x3B, 0xC2}},
    game::CodePatch{{0x94566, {0x8D, 0x14, 0x95, 0xAC, 0x0D}}, {0x8D, 0x14, 0xD5, 0x58, 0x1B}},
    game::CodePatch{{0x94577, {0x83, 0xF9, 0x3C, 0x7E, 0x0D}}, {0x83, 0xF9, 0x78, 0x7E, 0x0D}},
    game::CodePatch{{0x9457C, {0x83, 0xFA, 0x3C, 0x7F, 0x08}}, {0x83, 0xFA, 0x78, 0x7F, 0x08}},
    game::CodePatch{{0x941D9, {0x54, 0x02, 0x00, 0x00, 0x39}}, {0xA8, 0x04, 0x00, 0x00, 0x39}},
    game::CodePatch{{0x94223, {0x54, 0x02, 0x00, 0x00, 0x39}}, {0xA8, 0x04, 0x00, 0x00, 0x39}},
    game::CodePatch{{0x85B8F, {0x54, 0x02, 0x00, 0x00, 0x42}}, {0xA8, 0x04, 0x00, 0x00, 0x42}},
    game::CodePatch{{0x85BC0, {0xAC, 0xFD, 0xFF, 0xFF, 0x42}}, {0x58, 0xFB, 0xFF, 0xFF, 0x42}},
    game::CodePatch{{0x82F1C, {0x56, 0x55, 0x55, 0x55, 0xF7}}, {0xAB, 0xAA, 0xAA, 0x2A, 0xF7}},
    game::CodePatch{{0x82C37, {0x05, 0x00, 0x00, 0x00, 0x8B}}, {0x0A, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x83175, {0x05, 0x00, 0x00, 0x00, 0x8B}}, {0x0A, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x831B0, {0x05, 0x00, 0x00, 0x00, 0x8B}}, {0x0A, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x82635, {0x83, 0xE0, 0x05, 0x89, 0x47}}, {0x83, 0xE0, 0x0A, 0x89, 0x47}},
    game::CodePatch{{0x82660, {0x83, 0xE2, 0x05, 0x89, 0x77}}, {0x83, 0xE2, 0x0A, 0x89, 0x77}},
    game::CodePatch{{0x83555, {0x05, 0x00, 0x00, 0x00, 0xEB}}, {0x0A, 0x00, 0x00, 0x00, 0xEB}},
    game::CodePatch{{0x83566, {0x83, 0xE0, 0xFD, 0x83, 0xC0}}, {0x83, 0xE0, 0xFA, 0x83, 0xC0}},
    game::CodePatch{{0x83569, {0x83, 0xC0, 0x05, 0x89, 0x47}}, {0x83, 0xC0, 0x0A, 0x89, 0x47}},
    game::CodePatch{{0x83371, {0x05, 0x00, 0x00, 0x00, 0x8B}}, {0x0A, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x8505B, {0x83, 0xFA, 0xF2, 0x0F, 0x8C}}, {0x83, 0xFA, 0xE4, 0x0F, 0x8C}},
    game::CodePatch{{0x85084, {0x83, 0xFA, 0x09, 0x0F, 0x8C}}, {0x83, 0xFA, 0x12, 0x0F, 0x8C}},
    game::CodePatch{{0x8522D, {0x83, 0xEB, 0x03, 0x3B, 0xC8}}, {0x83, 0xEB, 0x06, 0x3B, 0xC8}},
    game::CodePatch{{0x8523E, {0x83, 0xE8, 0x03, 0x2B, 0xD1}}, {0x83, 0xE8, 0x06, 0x2B, 0xD1}},
    game::CodePatch{{0x854B1, {0x83, 0xFD, 0xF8, 0x7C, 0x6C}}, {0x83, 0xFD, 0xF0, 0x7C, 0x6C}},
    game::CodePatch{{0x856ED, {0x83, 0xC3, 0xFD, 0x83, 0xFB}}, {0x83, 0xC3, 0xFA, 0x83, 0xFB}},
    game::CodePatch{{0x856F0, {0x83, 0xFB, 0x09, 0x7C, 0x4D}}, {0x83, 0xFB, 0x12, 0x7C, 0x4D}},
    game::CodePatch{{0x857C6, {0x83, 0xFB, 0x05, 0x0F, 0x8C}}, {0x83, 0xFB, 0x0A, 0x0F, 0x8C}},
    game::CodePatch{{0x857E0, {0x83, 0xFB, 0xF8, 0x7C, 0x73}}, {0x83, 0xFB, 0xF0, 0x7C, 0x73}},
    game::CodePatch{{0x85954, {0x83, 0xED, 0x03, 0x3B, 0xC1}}, {0x83, 0xED, 0x06, 0x3B, 0xC1}},
    game::CodePatch{{0x85965, {0x83, 0xE9, 0x03, 0x2B, 0xD0}}, {0x83, 0xE9, 0x06, 0x2B, 0xD0}},
    game::CodePatch{{0x8D655, {0xC1, 0xFA, 0x05, 0x8B, 0xC2}}, {0xC1, 0xFA, 0x06, 0x8B, 0xC2}},
    game::CodePatch{{0x8D9DE, {0x83, 0xC0, 0x0F, 0x3B, 0xD8}}, {0x83, 0xC0, 0x1E, 0x3B, 0xD8}},
    game::CodePatch{{0x8DADF, {0x83, 0xC0, 0x0F, 0x3B, 0xD8}}, {0x83, 0xC0, 0x1E, 0x3B, 0xD8}},
    game::CodePatch{{0x8FACB, {0x83, 0xFA, 0x05, 0x0F, 0x8F}}, {0x83, 0xFA, 0x0B, 0x0F, 0x8F}},
    game::CodePatch{{0x8FB56, {0xB9, 0xFB, 0xFF, 0xFF, 0xFF}}, {0xB9, 0xF6, 0xFF, 0xFF, 0xFF}},
    game::CodePatch{{0x8FB6E, {0xB9, 0xF6, 0xFF, 0xFF, 0xFF}}, {0xB9, 0xEC, 0xFF, 0xFF, 0xFF}},
    game::CodePatch{{0x8FF3C, {0x83, 0xF9, 0x05, 0x0F, 0x8F}}, {0x83, 0xF9, 0x0B, 0x0F, 0x8F}},
    game::CodePatch{{0x90218, {0x83, 0xF9, 0x05, 0x0F, 0x8F}}, {0x83, 0xF9, 0x0B, 0x0F, 0x8F}},
    game::CodePatch{{0x81246, {0x68, 0x60, 0x09, 0x00, 0x00}}, {0x68, 0xC0, 0x12, 0x00, 0x00}},
    game::CodePatch{{0x80F06, {0x00, 0x00, 0x08, 0x0F, 0x82}}, {0x00, 0x00, 0x10, 0x0F, 0x82}},
    game::CodePatch{{0x94E43, {0x0A, 0x00, 0x00, 0x00, 0x8B}}, {0x14, 0x00, 0x00, 0x00, 0x8B}},
};

constexpr std::array tick_operands{
    game::ConstantOperand{{0x94073, {0x05, 0x10, 0x80, 0x15, 0x10}}, &ticks_per_minute},
    game::ConstantOperand{{0x839F9, {0x05, 0x80, 0x80, 0x15, 0x10}}, &scroll_divisor},
    game::ConstantOperand{{0x83B6B, {0x35, 0x80, 0x80, 0x15, 0x10}}, &scroll_divisor},
    game::ConstantOperand{{0x85AD6, {0x05, 0x80, 0x80, 0x15, 0x10}}, &scroll_divisor},
    game::ConstantOperand{{0x85D1B, {0x35, 0x80, 0x80, 0x15, 0x10}}, &scroll_divisor},
    game::ConstantOperand{{0x8FB30, {0x05, 0x90, 0x81, 0x15, 0x10}}, &spin_ticks},
    game::ConstantOperand{{0x8FB49, {0x05, 0xF0, 0x81, 0x15, 0x10}}, &spin_short_negative_ticks},
    game::ConstantOperand{{0x8FB61, {0x05, 0xE8, 0x81, 0x15, 0x10}}, &spin_negative_ticks},
    game::ConstantOperand{{0x8FF76, {0x05, 0xC8, 0x81, 0x15, 0x10}}, &spin_long_ticks},
    game::ConstantOperand{{0x90252, {0x05, 0x90, 0x81, 0x15, 0x10}}, &spin_ticks},
    game::ConstantOperand{{0x84EB6, {0x35, 0xE0, 0x80, 0x15, 0x10}}, &adjust_line_ticks},
};

constexpr std::array laser_alert_windows{
    frame_branch::Row{{0xDEF0, {0x83, 0xF8, 0x6E, 0x7D, 0x04}}, &Ctx::eax, std::nullopt, 220, Branch::greater_or_equal,
        0xDEF9, 0xDEF5},
    frame_branch::Row{
        {0xF53D, {0x83, 0xF9, 0x6E, 0x7E, 0x56}}, &Ctx::ecx, std::nullopt, 222, Branch::less, 0xF598, 0xF542},
};

bool g_installed = false;
safetyhook::InlineHook g_chart_load_hook;
safetyhook::InlineHook g_draw_adjust_whole_hook;
std::array<safetyhook::MidHook, laser_alert_windows.size()> g_alert_hooks;

char __stdcall hooked_chart_load(std::uintptr_t chart, std::uintptr_t path)
{
    const char loaded = g_chart_load_hook.stdcall<char>(chart, path);
    double_chart(chart);
    return loaded;
}

int __cdecl hooked_draw_adjust_whole(int ticks)
{
    return g_draw_adjust_whole_hook.ccall<int>(doubled(ticks));
}

void on_old_chart_bar_line(Ctx& ctx)
{
    const auto ticks = read<double>(ctx.esp);
    write(ctx.esp, std::trunc(ticks * stock_ticks_per_second / native_ticks_per_second));
}

void on_laser_look_ahead_store(Ctx& ctx)
{
    ctx.eax = doubled_register(ctx.eax);
}

void on_laser_near_window(Ctx& ctx)
{
    ctx.eax = stock_ticks_register(ctx.eax);
}

void on_laser_end_window(Ctx& ctx)
{
    ctx.ebx = stock_ticks_after_subtracting(ctx.ebx, read<std::int32_t>(ctx.ebp + laser_length_from_frame));
}

void on_laser_judge_end_window(Ctx& ctx)
{
    ctx.edx = stock_ticks_after_subtracting(ctx.edx, static_cast<std::int32_t>(ctx.ecx));
}

void on_laser_expected_position(Ctx& ctx)
{
    if (laser_judge_tick_stack::chain_step.get(ctx.esp) == 0) {
        return;
    }
    const std::int32_t ticks = laser_judge_tick_stack::ticks_since_start.get(ctx.esp);
    laser_judge_tick_stack::ticks_since_start.set(ctx.esp, doubled(stock_ticks_of_crossing(ticks)));
}

void on_bt_judge_offset(Ctx& ctx)
{
    ctx.ebx = stock_ticks_register(ctx.ebx);
}

void on_fx_judge_offset(Ctx& ctx)
{
    ctx.ebp = stock_ticks_register(ctx.ebp);
}

bool chain_step_due(std::uint32_t ticks_since_start, std::int32_t length)
{
    const std::int32_t ticks = stock_ticks_of_crossing(static_cast<std::int32_t>(ticks_since_start));
    return ticks >= chain_step_first_tick && ticks < stock_ticks(length);
}

void on_bt_hold_chain(Ctx& ctx)
{
    const bool due = chain_step_due(ctx.ebp, bt_hold_length.get(ctx.esi));
    ctx.eip = game::address(due ? bt_hold_chain_step : bt_hold_chain_skip);
}

void on_fx_hold_chain(Ctx& ctx)
{
    const bool due = chain_step_due(ctx.ebx, fx_hold_length.get(ctx.edi));
    ctx.eip = game::address(due ? fx_hold_chain_step : fx_hold_chain_skip);
}

void on_laser_warning_window(Ctx& ctx)
{
    ctx.edx += laser_warning_ticks;
}

void on_spin_start_behind(Ctx& ctx)
{
    --ctx.ecx;
}

void on_demo_end_from_clip(Ctx& ctx)
{
    ctx.ecx = doubled_register(ctx.ecx);
}

void on_demo_fade_window(Ctx& ctx)
{
    ctx.ecx -= demo_fade_ticks;
}

void on_sync_record_tick(Ctx& ctx)
{
    ctx.eax = stock_ticks_register(ctx.eax);
}

struct MidSite {
    CodeSite site;
    safetyhook::MidHookFn callback;
};

constexpr std::array mid_sites{
    MidSite{old_chart_bar_line, on_old_chart_bar_line},
    MidSite{laser_look_ahead_store, on_laser_look_ahead_store},
    MidSite{laser_near_window, on_laser_near_window},
    MidSite{laser_end_window, on_laser_end_window},
    MidSite{laser_judge_end_window, on_laser_judge_end_window},
    MidSite{laser_expected_position, on_laser_expected_position},
    MidSite{bt_judge_offset, on_bt_judge_offset},
    MidSite{fx_judge_offset, on_fx_judge_offset},
    MidSite{bt_hold_chain, on_bt_hold_chain},
    MidSite{fx_hold_chain, on_fx_hold_chain},
    MidSite{laser_warning_window, on_laser_warning_window},
    MidSite{spin_start_behind, on_spin_start_behind},
    MidSite{swing_start_behind, on_spin_start_behind},
    MidSite{demo_end_from_clip, on_demo_end_from_clip},
    MidSite{demo_fade_window, on_demo_fade_window},
    MidSite{sync_record_tick, on_sync_record_tick},
};

std::array<safetyhook::MidHook, mid_sites.size()> g_mid_hooks;

bool all_sites_match()
{
    for (const game::CodePatch& patch : tick_constants) {
        if (!game::matches(patch.site)) {
            return false;
        }
    }
    for (const game::ConstantOperand& operand : tick_operands) {
        if (!game::matches(operand.site)) {
            return false;
        }
    }
    for (const MidSite& mid : mid_sites) {
        if (!game::matches(mid.site)) {
            return false;
        }
    }
    return game::matches(chart_load) && game::matches(draw_adjust_whole)
        && frame_branch::all_match<laser_alert_windows>();
}

}

double ticks_per_second()
{
    return g_installed ? native_ticks_per_second : stock_ticks_per_second;
}

bool install()
{
    if (!all_sites_match()) {
        return false;
    }
    g_installed = true;
    game::patch_all(tick_constants);
    game::patch_all(tick_operands);
    g_chart_load_hook = game::inline_hook_at(chart_load, &hooked_chart_load);
    g_draw_adjust_whole_hook = game::inline_hook_at(draw_adjust_whole, &hooked_draw_adjust_whole);
    for (std::size_t i = 0; i < mid_sites.size(); ++i) {
        g_mid_hooks[i] = game::mid_hook_at(mid_sites[i].site, mid_sites[i].callback);
    }
    frame_branch::install<laser_alert_windows>(g_alert_hooks, std::make_index_sequence<laser_alert_windows.size()>());
    return g_chart_load_hook && g_draw_adjust_whole_hook;
}

}
