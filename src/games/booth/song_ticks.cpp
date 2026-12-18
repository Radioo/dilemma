#include "games/booth/song_ticks.h"

#include "core/memory.h"
#include "features/chart_ticks.h"
#include "features/demo_end.h"
#include "features/frame_branch.h"
#include "features/song_tick_clock.h"
#include "features/tick_units.h"
#include "games/booth/frame_loop.h"
#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <utility>

namespace dilemma::booth::song_ticks {

namespace {

using namespace tick_units;
using frame_branch::Branch;
using frame_branch::Ctx;

constexpr CodeSite vox_load{0x59860, {0x81, 0xEC, 0x3C, 0x04, 0x00}};
constexpr CodeSite visual_offset_store{0x55947, {0x89, 0x97, 0xAC, 0x00, 0x00}};
constexpr demo_end::Layout demo_songs{
    .clip_length_store{0x4FF3E, {0x89, 0x8B, 0x80, 0x00, 0x00}},
    .end_check{0x4F5F7, {0x3B, 0x96, 0x80, 0x00, 0x00}},
    .end_unchecked = 0x4F648,
    .song_fade_check{0x4FC41, {0x39, 0x82, 0x90, 0x00, 0x00}},
    .song_fade_limit = &Ctx::eax,
    .song_fade_work = &Ctx::edx,
    .previous_tick{0x90},
    .movie_fade_check{0x5007E, {0x83, 0xE9, 0x5A, 0x39, 0x8E}},
    .movie_end_check{0x500CB, {0x83, 0xC4, 0x0C, 0x3B, 0x54}},
};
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
constexpr CodeSite laser_expected_position{0x51A2B, {0x0F, 0xB7, 0x46, 0x20, 0x0F}};
namespace laser_judge_tick_stack {
constexpr Field<std::int32_t> ticks_since_start{0x18};
}
constexpr CodeSite laser_countdown{0x51BBC, {0x8B, 0x41, 0x1C, 0x85, 0xC0}};
constexpr std::uintptr_t laser_lane_stride = 0x20;
constexpr Field<std::uint32_t> laser_slot_lane{0x00};
constexpr Field<std::int32_t> laser_grace{0x1C};
constexpr Field<std::int32_t> knob_turn{0x20};

constexpr song_tick_clock::Layout song_clock{
    .start_check{0x570F0, {0x8B, 0x45, 0x08, 0xE8, 0x78}},
    .start_checked = 0x57153,
    .advance{0x55BAD, {0x83, 0xBE, 0x94, 0x00, 0x00}},
    .start_time_taken{0x55C2A, {0x8B, 0x8E, 0x94, 0x00, 0x00}},
    .done = 0x55C61,
    .tick{0x94},
    .behind{0x98},
    .target{0x9C},
    .rules{.hold_ahead = 5, .behind_frames = 10, .far_behind = 3, .starts_at_zero = false},
};

constexpr chart_ticks::Layout chart_reader{
    .read{0x57240, {0x57, 0xE8, 0x7A, 0x3E, 0x00}},
    .skipped_ticks_check{0x5B32C, {0x3B, 0xDA, 0x7E, 0x03, 0x01}},
    .ticks_advanced = &Ctx::ebx,
    .counted = 0x5B33C,
};

constexpr double ticks_per_minute = 7200.0;
constexpr double scroll_divisor = 57600.0;
constexpr double tilt_ticks_per_bar = 28800.0;
constexpr double spin_negative_ticks = -50400.0;
constexpr double spin_ticks = 21600.0;

constexpr std::array tick_constants{
    game::CodePatch{{0x55B88, {0x6A, 0x3C, 0x52, 0x50, 0xE8}}, {0x6A, 0x78, 0x52, 0x50, 0xE8}},
    game::CodePatch{{0x5B181, {0x54, 0x02, 0x00, 0x00, 0x83}}, {0xA8, 0x04, 0x00, 0x00, 0x83}},
    game::CodePatch{{0x533E0, {0x54, 0x02, 0x00, 0x00, 0x41}}, {0xA8, 0x04, 0x00, 0x00, 0x41}},
    game::CodePatch{{0x5340F, {0xAC, 0xFD, 0xFF, 0xFF, 0x42}}, {0x58, 0xFB, 0xFF, 0xFF, 0x42}},
    game::CodePatch{{0x52EC3, {0x83, 0xE9, 0x03, 0x3B, 0xC2}}, {0x83, 0xE9, 0x06, 0x3B, 0xC2}},
    game::CodePatch{{0x52ED4, {0x83, 0xEA, 0x03, 0x2B, 0xE8}}, {0x83, 0xEA, 0x06, 0x2B, 0xE8}},
    game::CodePatch{{0x5158B, {0x56, 0x55, 0x55, 0x55, 0xF7}}, {0xAB, 0xAA, 0xAA, 0x2A, 0xF7}},
    game::CodePatch{{0x512DA, {0x05, 0x00, 0x00, 0x00, 0x8B}}, {0x0A, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x51837, {0x05, 0x00, 0x00, 0x00, 0x8B}}, {0x0A, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x51872, {0x05, 0x00, 0x00, 0x00, 0x8B}}, {0x0A, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x50D65, {0x83, 0xE1, 0x05, 0x89, 0x4E}}, {0x83, 0xE1, 0x0A, 0x89, 0x4E}},
    game::CodePatch{{0x50D90, {0x83, 0xE1, 0x05, 0x89, 0x4E}}, {0x83, 0xE1, 0x0A, 0x89, 0x4E}},
    game::CodePatch{{0x59376, {0x83, 0xF9, 0x05, 0x0F, 0x8F}}, {0x83, 0xF9, 0x0B, 0x0F, 0x8F}},
    game::CodePatch{{0x58FD2, {0x83, 0xFA, 0x05, 0x0F, 0x8F}}, {0x83, 0xFA, 0x0B, 0x0F, 0x8F}},
    game::CodePatch{{0x59038, {0xB9, 0xF6, 0xFF, 0xFF, 0xFF}}, {0xB9, 0xEC, 0xFF, 0xFF, 0xFF}},
    game::CodePatch{{0x56DB8, {0xC1, 0xFA, 0x05, 0x8B, 0xCA}}, {0xC1, 0xFA, 0x06, 0x8B, 0xCA}},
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

constexpr std::array laser_alert_windows{
    frame_branch::Row{{0xCAA0, {0x83, 0xF8, 0x6E, 0x7D, 0x04}}, &Ctx::eax, std::nullopt, 220, Branch::greater_or_equal,
        0xCAA9, 0xCAA5},
    frame_branch::Row{
        {0xDEAE, {0x83, 0xF8, 0x6E, 0x7E, 0x3F}}, &Ctx::eax, std::nullopt, 222, Branch::less, 0xDEF2, 0xDEB3},
};

bool g_installed = false;
LaserJudge g_laser_judge;
safetyhook::MidHook g_laser_countdown_hook;
safetyhook::InlineHook g_vox_load_hook;
safetyhook::MidHook g_visual_offset_hook;
safetyhook::MidHook g_laser_warning_hook;
safetyhook::MidHook g_laser_near_hook;
safetyhook::MidHook g_laser_end_hook;
safetyhook::MidHook g_laser_judge_end_hook;
safetyhook::MidHook g_bt_offset_hook;
safetyhook::MidHook g_bt_expire_hook;
safetyhook::MidHook g_fx_relative_hook;
safetyhook::MidHook g_fx_length_hook;
safetyhook::MidHook g_laser_expected_hook;
std::array<safetyhook::MidHook, laser_alert_windows.size()> g_alert_hooks;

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
    const std::uintptr_t lane = ctx.edi + laser_slot_lane.get(ctx.esi) * laser_lane_stride;
    g_laser_judge = {.tick = static_cast<std::int32_t>(ctx.eax), .grace = laser_grace.get(lane)};
    ctx.edx = stock_ticks_after_subtracting(ctx.edx, static_cast<std::int32_t>(ctx.ecx));
}

void on_laser_countdown(safetyhook::Context& ctx)
{
    laser_grace.set(ctx.ecx, laser_grace_to_count_down(laser_grace.get(ctx.ecx), g_laser_judge));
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
    ctx.ebp = stock_ticks_register(ctx.ebp);
}

void on_laser_expected_position(safetyhook::Context& ctx)
{
    const std::int32_t ticks = laser_judge_tick_stack::ticks_since_start.get(ctx.esp);
    laser_judge_tick_stack::ticks_since_start.set(ctx.esp, followed_laser_ticks(ticks, knob_turn.get(ctx.ebp)));
}

void on_fx_length_store(safetyhook::Context& ctx)
{
    ctx.ecx = stock_ticks_register(ctx.ecx);
}

bool all_sites_match()
{
    if (!song_tick_clock::matches(song_clock) || !chart_ticks::matches(chart_reader)
        || !frame_branch::all_match<laser_alert_windows>()) {
        return false;
    }
    for (const game::CodePatch& patch : tick_constants) {
        if (!game::matches(patch.site)) {
            return false;
        }
    }
    const auto operand_matches = [](const game::ConstantOperand& operand) { return game::matches(operand.site); };
    const auto site_matches = [](const CodeSite* site) { return game::matches(*site); };
    const std::array sites{&vox_load, &visual_offset_store, &laser_warning_window, &laser_near_window,
        &laser_end_window, &laser_judge_end_window, &bt_judge_offset, &bt_expire_window, &fx_relative_tick,
        &fx_length_store, &laser_expected_position, &laser_countdown};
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
    g_laser_warning_hook = game::mid_hook_at(laser_warning_window, on_laser_warning_window);
    g_laser_near_hook = game::mid_hook_at(laser_near_window, on_laser_near_window);
    g_laser_end_hook = game::mid_hook_at(laser_end_window, on_laser_end_window);
    g_laser_judge_end_hook = game::mid_hook_at(laser_judge_end_window, on_laser_judge_end_window);
    g_bt_offset_hook = game::mid_hook_at(bt_judge_offset, on_bt_judge_offset);
    g_bt_expire_hook = game::mid_hook_at(bt_expire_window, on_bt_expire_window);
    g_fx_relative_hook = game::mid_hook_at(fx_relative_tick, on_fx_relative_tick);
    g_fx_length_hook = game::mid_hook_at(fx_length_store, on_fx_length_store);
    g_laser_expected_hook = game::mid_hook_at(laser_expected_position, on_laser_expected_position);
    g_laser_countdown_hook = game::mid_hook_at(laser_countdown, on_laser_countdown);
    frame_branch::install<laser_alert_windows>(g_alert_hooks, std::make_index_sequence<laser_alert_windows.size()>());
    return song_tick_clock::install(song_clock, frame_loop::updates)
        && chart_ticks::install(chart_reader, frame_loop::updates) && demo_end::install(demo_songs, frame_loop::updates)
        && g_vox_load_hook && g_visual_offset_hook && g_laser_warning_hook && g_laser_near_hook && g_laser_end_hook
        && g_laser_judge_end_hook && g_bt_offset_hook && g_bt_expire_hook && g_fx_relative_hook && g_fx_length_hook
        && g_laser_expected_hook && g_laser_countdown_hook;
}

}
