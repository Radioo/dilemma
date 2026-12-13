#include "games/infinite_infection/gameplay_rate.h"
#include "core/units.h"

#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

namespace dilemma::infinite_infection::gameplay_rate {

namespace {

constexpr std::array frame_constants{
    game::CodePatch{{0x8A3D9, {0x10, 0x0E, 0x00, 0x00, 0xF7}}, {0x20, 0x1C, 0x00, 0x00, 0xF7}},
    game::CodePatch{{0x8A3E1, {0x58, 0x02, 0x00, 0x00, 0x89}}, {0xB0, 0x04, 0x00, 0x00, 0x89}},
    game::CodePatch{{0x8A789, {0x10, 0x0E, 0x00, 0x00, 0xF7}}, {0x20, 0x1C, 0x00, 0x00, 0xF7}},
    game::CodePatch{{0x8A791, {0x83, 0xC2, 0x1E, 0x89, 0x15}}, {0x83, 0xC2, 0x3C, 0x89, 0x15}},
    game::CodePatch{{0x8A759, {0x3C, 0x00, 0x00, 0x00, 0x5B}}, {0x78, 0x00, 0x00, 0x00, 0x5B}},
    game::CodePatch{{0xB28D4, {0x3C, 0x00, 0x00, 0x00, 0x48}}, {0x78, 0x00, 0x00, 0x00, 0x48}},
    game::CodePatch{{0xB298B, {0x87, 0x00, 0x00, 0x00, 0xB0}}, {0x0E, 0x01, 0x00, 0x00, 0xB0}},
    game::CodePatch{{0xB2F27, {0x87, 0x00, 0x00, 0x00, 0x5F}}, {0x0E, 0x01, 0x00, 0x00, 0x5F}},
    game::CodePatch{{0xCF35, {0x12, 0x00, 0x00, 0x00, 0xEB}}, {0x24, 0x00, 0x00, 0x00, 0xEB}},
    game::CodePatch{{0x8D24D, {0x00, 0x00, 0x01, 0x8B, 0x4D}}, {0x00, 0x00, 0x03, 0x8B, 0x4D}},
    game::CodePatch{{0x8F40D, {0x1F, 0x00, 0x00, 0x00, 0x89}}, {0x3E, 0x00, 0x00, 0x00, 0x89}},
    game::CodePatch{{0xA483, {0x46, 0x00, 0x00, 0x00, 0xC3}}, {0x8C, 0x00, 0x00, 0x00, 0xC3}},
    game::CodePatch{{0xBA62, {0x2C, 0x01, 0x00, 0x00, 0x7E}}, {0x59, 0x02, 0x00, 0x00, 0x7E}},
    game::CodePatch{{0xBBA8, {0xB4, 0x00, 0x00, 0x00, 0x8B}}, {0x68, 0x01, 0x00, 0x00, 0x8B}},
    game::CodePatch{{0xE99D, {0x83, 0xC0, 0xCE, 0x89, 0x85}}, {0x83, 0xC0, 0xE7, 0x89, 0x85}},
    game::CodePatch{{0xDBC21, {0x01, 0x00, 0x00, 0x00, 0x89}}, {0x02, 0x00, 0x00, 0x00, 0x89}},
};

constexpr double lane_tilt_step_per_update = 128.0;

constexpr std::array frame_operands{
    game::ConstantOperand{{0x83BD2, {0x25, 0x30, 0x80, 0x15, 0x10}}, &lane_tilt_step_per_update},
    game::ConstantOperand{{0x83BF7, {0x05, 0x30, 0x80, 0x15, 0x10}}, &lane_tilt_step_per_update},
    game::ConstantOperand{{0x83C33, {0x05, 0x30, 0x80, 0x15, 0x10}}, &lane_tilt_step_per_update},
    game::ConstantOperand{{0x83C4E, {0x25, 0x30, 0x80, 0x15, 0x10}}, &lane_tilt_step_per_update},
    game::ConstantOperand{{0x83CA8, {0x05, 0x30, 0x80, 0x15, 0x10}}, &lane_tilt_step_per_update},
    game::ConstantOperand{{0x83CD7, {0x25, 0x30, 0x80, 0x15, 0x10}}, &lane_tilt_step_per_update},
};

constexpr Field<std::int32_t> lane_shift_half_pixels{0x14C};
constexpr CodeSite lane_shift_before_draw{0x8F732, {0xE8, 0x39, 0x03, 0x00, 0x00}};
constexpr CodeSite lane_shift_draw_load{0x8F737, {0xDB, 0x83, 0x4C, 0x01, 0x00}};
constexpr CodeSite lane_shift_slam_impulse{0x8F3EE, {0x01, 0x83, 0x4C, 0x01, 0x00}};
constexpr CodeSite lane_shift_hud_load{0x8D583, {0x50, 0x8B, 0x45, 0x08, 0x52}};
constexpr std::uint8_t fld_float_opcode = 0xD9;
constexpr std::uint8_t absolute_operand = 0x05;
constexpr std::size_t fld_absolute_size = 6;

constexpr CodeSite debug_countdown_start{0x8A35B, {0x89, 0x15, 0x3C, 0x2F, 0xBD}};
constexpr CodeSite chart_end_frames{0x8DA01, {0x0F, 0x86, 0xA2, 0x03, 0x00}};
constexpr Field<std::int32_t> chart_end_updates{0x1B8};
constexpr std::int32_t chart_end_wait_updates = 3;
constexpr CodeSite scroll_number_ratio_period{0xDBC11, {0x89, 0x46, 0x10, 0x59, 0xC3}};
constexpr CodeSite link_reconnect_wait{0xB6B26, {0xD1, 0xF8, 0x83, 0xC0, 0x3C}};
constexpr std::uintptr_t link_reconnect_wait_computed = 0xB6B2B;
constexpr std::int32_t link_reconnect_first_wait_frames = 60;
constexpr CodeSite scroll_number_default_period{0xDBABC, {0xC7, 0x40, 0x14, 0x00, 0x00}};
constexpr Field<std::int32_t> scroll_number_period{0x10};
constexpr std::int32_t scroll_number_default_updates = 2;
constexpr CodeSite lamp_ramp_frames{0xDED16, {0xB9, 0x3C, 0x00, 0x00, 0x00}};
constexpr CodeSite lamp_blink_frames{0xDED90, {0xB9, 0x78, 0x00, 0x00, 0x00}};
constexpr CodeSite laser_wave_head{0x83082, {0x8B, 0xB7, 0x24, 0x2D, 0x00}};
constexpr std::uintptr_t laser_wave_head_stored = 0x830CB;
constexpr game::CodePatch laser_wave_head_keep_half_units{
    {0x83141, {0x66, 0x89, 0x8F, 0x34, 0x2D}}, {0xEB, 0x05, 0x90, 0x90, 0x90}};
constexpr Field<std::uintptr_t> air_tex_wave{0x2D24};
constexpr Field<std::int16_t> air_tex_wave_head_half_units{0x2D34};
constexpr std::int32_t wave_head_step_half_units = 5;

namespace globals {
constexpr game::Global<std::int32_t> debug_screen_countdown{0x1843DC};
constexpr game::Global<std::int32_t> debug_result_countdown{0x1843E0};
}
constexpr std::int32_t debug_screen_countdown_stock = 1800;
constexpr std::int32_t debug_result_countdown_stock = 60;

constexpr std::uint32_t zero_flag = 0x40;
constexpr std::uint32_t carry_flag = 0x01;

std::uint32_t doubled(std::uint32_t frames)
{
    return static_cast<std::uint32_t>(static_cast<std::int32_t>(frames) * 2);
}

void on_debug_countdown_start(safetyhook::Context& ctx)
{
    ctx.edx = doubled(ctx.edx);
}

void on_chart_end_frames(safetyhook::Context& ctx)
{
    const bool waiting = chart_end_updates.get(ctx.ebp) <= chart_end_wait_updates;
    ctx.eflags = (ctx.eflags & ~(zero_flag | carry_flag)) | (waiting ? zero_flag : 0u);
}

void on_link_reconnect_wait(safetyhook::Context& ctx)
{
    const std::int32_t frames = (static_cast<std::int32_t>(ctx.eax) >> 1) + link_reconnect_first_wait_frames;
    ctx.eax = doubled(static_cast<std::uint32_t>(frames));
    ctx.eip = game::address(link_reconnect_wait_computed);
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

float g_lane_shift_pixels = 0.0f;

void on_lane_shift_before_draw(safetyhook::Context& ctx)
{
    g_lane_shift_pixels = static_cast<float>(lane_shift_half_pixels.get(ctx.ebx)) * units::half;
}

void on_lane_shift_slam_impulse(safetyhook::Context& ctx)
{
    ctx.eax = doubled(ctx.eax);
}

void on_lane_shift_hud_load(safetyhook::Context& ctx)
{
    ctx.edx = static_cast<std::uint32_t>(static_cast<std::int32_t>(ctx.edx) / 2);
}

void double_starting_countdown(const game::Global<std::int32_t>& countdown, std::int32_t stock)
{
    if (countdown.get() == stock) {
        countdown.set(stock * 2);
    }
}

struct MidSite {
    CodeSite site;
    safetyhook::MidHookFn callback;
};

constexpr std::array mid_sites{
    MidSite{debug_countdown_start, on_debug_countdown_start},
    MidSite{chart_end_frames, on_chart_end_frames},
    MidSite{scroll_number_ratio_period, on_scroll_number_ratio_period},
    MidSite{link_reconnect_wait, on_link_reconnect_wait},
    MidSite{scroll_number_default_period, on_scroll_number_default_period},
    MidSite{lamp_ramp_frames, on_lamp_frames},
    MidSite{lamp_blink_frames, on_lamp_frames},
    MidSite{laser_wave_head, on_laser_wave_head},
    MidSite{lane_shift_before_draw, on_lane_shift_before_draw},
    MidSite{lane_shift_hud_load, on_lane_shift_hud_load},
    MidSite{lane_shift_slam_impulse, on_lane_shift_slam_impulse},
};

std::array<safetyhook::MidHook, mid_sites.size()> g_mid_hooks;

bool all_sites_match()
{
    for (const game::CodePatch& patch : frame_constants) {
        if (!game::matches(patch.site)) {
            return false;
        }
    }
    for (const MidSite& mid : mid_sites) {
        if (!game::matches(mid.site)) {
            return false;
        }
    }
    for (const game::ConstantOperand& operand : frame_operands) {
        if (!game::matches(operand.site)) {
            return false;
        }
    }
    return game::matches(laser_wave_head_keep_half_units.site) && game::matches(lane_shift_draw_load);
}

bool load_lane_shift_from_float()
{
    const std::uintptr_t source = address_of(&g_lane_shift_pixels);
    std::array<std::uint8_t, fld_absolute_size> load_float{fld_float_opcode, absolute_operand};
    std::memcpy(load_float.data() + 2, &source, sizeof(source));
    return game::patch_code(lane_shift_draw_load, load_float);
}

}

bool install()
{
    if (!all_sites_match()) {
        return false;
    }
    game::patch_all(frame_constants);
    game::patch_all(frame_operands);
    game::patch_code(laser_wave_head_keep_half_units.site, laser_wave_head_keep_half_units.replacement);
    for (std::size_t i = 0; i < mid_sites.size(); ++i) {
        g_mid_hooks[i] = game::mid_hook_at(mid_sites[i].site, mid_sites[i].callback);
    }
    double_starting_countdown(globals::debug_screen_countdown, debug_screen_countdown_stock);
    double_starting_countdown(globals::debug_result_countdown, debug_result_countdown_stock);
    return load_lane_shift_from_float();
}

}
