#include "games/booth/gameplay_rate.h"
#include "core/units.h"

#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

namespace dilemma::booth::gameplay_rate {

namespace {

struct HalvedStep {
    CodeSite site;
    CodeBytes replacement;
};

constexpr std::array halved_steps{
    HalvedStep{{0x594BB, {0x05, 0x94, 0xFE, 0xFF, 0xFF}}, {0x05, 0x4A, 0xFF, 0xFF, 0xFF}},
    HalvedStep{{0x594D9, {0x05, 0x6C, 0x01, 0x00, 0x00}}, {0x05, 0xB6, 0x00, 0x00, 0x00}},
    HalvedStep{{0x59691, {0xB8, 0xB6, 0x00, 0x00, 0x00}}, {0xB8, 0x5B, 0x00, 0x00, 0x00}},
    HalvedStep{{0x596C2, {0xB8, 0x4A, 0xFF, 0xFF, 0xFF}}, {0xB8, 0xA5, 0xFF, 0xFF, 0xFF}},
};

constexpr double hud_fade_in_updates = 20.0;
constexpr double hud_fade_out_step = 0.03125;

constexpr std::array hud_frame_constants{
    game::CodePatch{{0x7FA01, {0x01, 0x00, 0x00, 0x00, 0x89}}, {0x02, 0x00, 0x00, 0x00, 0x89}},
    game::CodePatch{{0xCB99, {0x1E, 0x00, 0x00, 0x00, 0xEB}}, {0x3C, 0x00, 0x00, 0x00, 0xEB}},
    game::CodePatch{{0xCBAB, {0x3C, 0x00, 0x00, 0x00, 0x89}}, {0x78, 0x00, 0x00, 0x00, 0x89}},
    game::CodePatch{{0xC783, {0xA4, 0x01, 0x00, 0x00, 0x0F}}, {0x48, 0x03, 0x00, 0x00, 0x0F}},
    game::CodePatch{{0xC85A, {0xCC, 0x00, 0x00, 0x00, 0x10}}, {0xCC, 0x00, 0x00, 0x00, 0x20}},
    game::CodePatch{{0xC926, {0xA4, 0x01, 0x00, 0x00, 0xC3}}, {0x48, 0x03, 0x00, 0x00, 0xC3}},
    game::CodePatch{{0x55F24, {0x10, 0x0E, 0x00, 0x00, 0xF7}}, {0x20, 0x1C, 0x00, 0x00, 0xF7}},
    game::CodePatch{{0x55F2C, {0x58, 0x02, 0x00, 0x00, 0x89}}, {0xB0, 0x04, 0x00, 0x00, 0x89}},
    game::CodePatch{{0x563FA, {0x10, 0x0E, 0x00, 0x00, 0xF7}}, {0x20, 0x1C, 0x00, 0x00, 0xF7}},
    game::CodePatch{{0x56402, {0x83, 0xC2, 0x1E, 0x89, 0x15}}, {0x83, 0xC2, 0x3C, 0x89, 0x15}},
    game::CodePatch{{0x563CA, {0x3C, 0x00, 0x00, 0x00, 0x5B}}, {0x78, 0x00, 0x00, 0x00, 0x5B}},
    game::CodePatch{{0x69F44, {0x3C, 0x00, 0x00, 0x00, 0x48}}, {0x78, 0x00, 0x00, 0x00, 0x48}},
    game::CodePatch{{0x69FFB, {0x87, 0x00, 0x00, 0x00, 0xB0}}, {0x0E, 0x01, 0x00, 0x00, 0xB0}},
    game::CodePatch{{0x6A547, {0x87, 0x00, 0x00, 0x00, 0x5F}}, {0x0E, 0x01, 0x00, 0x00, 0x5F}},
    game::CodePatch{{0x74B7B, {0x1E, 0x00, 0x00, 0x00, 0x89}}, {0x3C, 0x00, 0x00, 0x00, 0x89}},
    game::CodePatch{{0x8FC3, {0x78, 0x00, 0x00, 0x00, 0x8B}}, {0xF0, 0x00, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0x589AE, {0x83, 0xF8, 0x1F, 0x89, 0x06}}, {0x83, 0xF8, 0x3E, 0x89, 0x06}},
    game::CodePatch{{0xBD7E, {0x12, 0x00, 0x00, 0x00, 0xEB}}, {0x24, 0x00, 0x00, 0x00, 0xEB}},
};

constexpr CodeSite scroll_number_ratio_period{0x7F9F1, {0x89, 0x46, 0x10, 0x59, 0xC3}};
constexpr CodeSite scroll_number_default_period{0x7F8BC, {0xC7, 0x40, 0x14, 0x00, 0x00}};
constexpr Field<std::int32_t> scroll_number_period{0x10};
constexpr std::int32_t scroll_number_default_updates = 2;
constexpr CodeSite lamp_ramp_frames{0x82576, {0xB9, 0x3C, 0x00, 0x00, 0x00}};
constexpr CodeSite lamp_blink_frames{0x825F0, {0xB9, 0x78, 0x00, 0x00, 0x00}};

constexpr CodeSite debug_countdown_start{0x55EAC, {0x89, 0x15, 0xAC, 0x0B, 0x43}};
constexpr CodeSite scene_first_frames{0x57314, {0x88, 0x51, 0x18, 0x8B, 0x50}};
constexpr Field<std::int32_t> scene_frames{0x168};
constexpr std::int32_t scene_first_frame_updates = 3;
constexpr CodeSite chart_end_frames{0x5785B, {0x0F, 0x86, 0x3A, 0x02, 0x00}};
constexpr Field<std::int32_t> chart_end_updates{0x16C};
constexpr std::int32_t chart_end_wait_updates = 3;
constexpr Field<std::int32_t> lane_shift_half_pixels{0x100};
constexpr CodeSite lane_shift_before_draw{0x58B33, {0x8B, 0xC5, 0xE8, 0xD6, 0x03}};
constexpr CodeSite lane_shift_draw_load{0x58B3A, {0xDB, 0x85, 0x00, 0x01, 0x00}};
constexpr CodeSite lane_shift_hud_load{0x574C2, {0x8B, 0x75, 0x08, 0x50, 0x52}};
constexpr std::uint8_t fld_float_opcode = 0xD9;
constexpr std::uint8_t absolute_operand = 0x05;
constexpr std::size_t fld_absolute_size = 6;
constexpr CodeSite monitor_hold_store{0x9F90, {0x89, 0xBE, 0xD4, 0x00, 0x00}};

namespace globals {
constexpr game::Global<std::int32_t> debug_screen_countdown{0x105D34};
constexpr game::Global<std::int32_t> debug_result_countdown{0x105D38};
}
constexpr std::int32_t debug_screen_countdown_stock = 1800;
constexpr std::int32_t debug_result_countdown_stock = 60;

constexpr std::uint32_t zero_flag = 0x40;
constexpr std::uint32_t carry_flag = 0x01;

constexpr std::array hud_frame_operands{
    game::ConstantOperand{{0xC707, {0x35, 0x38, 0xFB, 0x0D, 0x10}}, &hud_fade_in_updates},
    game::ConstantOperand{{0xC7E6, {0x0D, 0x80, 0xFA, 0x0D, 0x10}}, &hud_fade_out_step},
};

constexpr CodeSite laser_wave_head{0x516F2, {0x8B, 0xB7, 0x34, 0x2B, 0x00}};
constexpr std::uintptr_t laser_wave_head_stored = 0x5173B;
constexpr game::CodePatch laser_wave_head_keep_half_units{
    {0x517B1, {0x66, 0x89, 0x8F, 0x44, 0x2B}}, {0xEB, 0x05, 0x90, 0x90, 0x90}};
constexpr Field<std::uintptr_t> air_tex_wave{0x2B34};
constexpr Field<std::int16_t> air_tex_wave_head_half_units{0x2B44};
constexpr std::int32_t wave_head_step_half_units = 5;

safetyhook::MidHook g_laser_wave_hook;
safetyhook::MidHook g_debug_countdown_hook;
safetyhook::MidHook g_scene_first_frames_hook;
safetyhook::MidHook g_chart_end_frames_hook;
safetyhook::MidHook g_monitor_hold_hook;
safetyhook::MidHook g_scroll_number_ratio_period_hook;
safetyhook::MidHook g_scroll_number_period_hook;
safetyhook::MidHook g_lamp_ramp_hook;
safetyhook::MidHook g_lamp_blink_hook;
safetyhook::MidHook g_lane_shift_draw_hook;
safetyhook::MidHook g_lane_shift_hud_hook;
float g_lane_shift_pixels = 0.0f;

std::uint32_t doubled(std::uint32_t frames)
{
    return static_cast<std::uint32_t>(static_cast<std::int32_t>(frames) * 2);
}

void on_debug_countdown_start(safetyhook::Context& ctx)
{
    ctx.edx = doubled(ctx.edx);
}

void on_scene_first_frames(safetyhook::Context& ctx)
{
    const bool first_frames = scene_frames.get(ctx.ebp) <= scene_first_frame_updates;
    ctx.edx = (ctx.edx & ~units::low_byte_mask) | (first_frames ? 1U : 0U);
}

void on_chart_end_frames(safetyhook::Context& ctx)
{
    const bool waiting = chart_end_updates.get(ctx.ebp) <= chart_end_wait_updates;
    ctx.eflags = (ctx.eflags & ~(zero_flag | carry_flag)) | (waiting ? zero_flag : 0u);
}

void on_monitor_hold_store(safetyhook::Context& ctx)
{
    ctx.edi = doubled(ctx.edi);
}

void on_scroll_number_ratio_period(safetyhook::Context& ctx)
{
    ctx.eax = doubled(ctx.eax);
}

void on_scroll_number_default_period(safetyhook::Context& ctx)
{
    scroll_number_period.set(ctx.eax, scroll_number_default_updates);
}

void on_lamp_frames(safetyhook::Context& ctx)
{
    ctx.eax = static_cast<std::uint32_t>(static_cast<std::int32_t>(ctx.eax) >> 1);
}

void on_lane_shift_before_draw(safetyhook::Context& ctx)
{
    g_lane_shift_pixels = static_cast<float>(lane_shift_half_pixels.get(ctx.ebp)) * units::half;
}

void on_lane_shift_hud_load(safetyhook::Context& ctx)
{
    ctx.edx = static_cast<std::uint32_t>(static_cast<std::int32_t>(ctx.edx) / 2);
}

void install_lane_shift()
{
    if (!game::matches(lane_shift_before_draw) || !game::matches(lane_shift_draw_load)
        || !game::matches(lane_shift_hud_load)) {
        return;
    }
    const std::uintptr_t source = address_of(&g_lane_shift_pixels);
    std::array<std::uint8_t, fld_absolute_size> load_float{fld_float_opcode, absolute_operand};
    std::memcpy(load_float.data() + 2, &source, sizeof(source));
    g_lane_shift_draw_hook = game::mid_hook_at(lane_shift_before_draw, on_lane_shift_before_draw);
    g_lane_shift_hud_hook = game::mid_hook_at(lane_shift_hud_load, on_lane_shift_hud_load);
    game::patch_code(lane_shift_draw_load, load_float);
}

void double_starting_countdown(const game::Global<std::int32_t>& countdown, std::int32_t stock)
{
    if (countdown.get() == stock) {
        countdown.set(stock * 2);
    }
}

std::int32_t next_wave_head_half_units(std::int32_t target, std::int32_t previous)
{
    if (target != 0) {
        return std::clamp(2 * target, previous - wave_head_step_half_units, previous + wave_head_step_half_units);
    }
    if (previous == 0) {
        return 0;
    }
    return previous > 0 ? previous - 1 : previous + 1;
}

void on_laser_wave_head(safetyhook::Context& ctx)
{
    const std::uintptr_t wave = air_tex_wave.get(ctx.edi);
    const std::int32_t next
        = next_wave_head_half_units(read<std::int16_t>(wave), air_tex_wave_head_half_units.get(ctx.edi));
    air_tex_wave_head_half_units.set(ctx.edi, static_cast<std::int16_t>(next));
    ctx.eax = static_cast<std::uint32_t>(next / 2);
    ctx.esi = wave;
    ctx.eip = game::address(laser_wave_head_stored);
}

void install_laser_wave_head()
{
    if (!game::matches(laser_wave_head) || !game::matches(laser_wave_head_keep_half_units.site)) {
        return;
    }
    g_laser_wave_hook = game::mid_hook_at(laser_wave_head, on_laser_wave_head);
    game::patch_code(laser_wave_head_keep_half_units.site, laser_wave_head_keep_half_units.replacement);
}

}

void install()
{
    for (const HalvedStep& step : halved_steps) {
        game::patch_code(step.site, step.replacement);
    }
    game::patch_all(hud_frame_constants);
    game::patch_all(hud_frame_operands);
    install_laser_wave_head();
    g_debug_countdown_hook = game::mid_hook_at(debug_countdown_start, on_debug_countdown_start);
    g_scene_first_frames_hook = game::mid_hook_at(scene_first_frames, on_scene_first_frames);
    g_chart_end_frames_hook = game::mid_hook_at(chart_end_frames, on_chart_end_frames);
    g_monitor_hold_hook = game::mid_hook_at(monitor_hold_store, on_monitor_hold_store);
    g_scroll_number_ratio_period_hook = game::mid_hook_at(scroll_number_ratio_period, on_scroll_number_ratio_period);
    g_scroll_number_period_hook = game::mid_hook_at(scroll_number_default_period, on_scroll_number_default_period);
    g_lamp_ramp_hook = game::mid_hook_at(lamp_ramp_frames, on_lamp_frames);
    g_lamp_blink_hook = game::mid_hook_at(lamp_blink_frames, on_lamp_frames);
    install_lane_shift();
    double_starting_countdown(globals::debug_screen_countdown, debug_screen_countdown_stock);
    double_starting_countdown(globals::debug_result_countdown, debug_result_countdown_stock);
}

}
