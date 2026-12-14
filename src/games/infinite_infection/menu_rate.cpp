#include "games/infinite_infection/menu_rate.h"
#include "core/keypad_presses.h"
#include "core/units.h"
#include "features/frame_branch.h"

#include "features/machine_handover.h"
#include "features/network_pump.h"
#include "games/infinite_infection/frame_loop.h"
#include "games/infinite_infection/game_layout.h"
#include "hook/game_module.h"

#include <array>
#include <cstdint>

namespace dilemma::infinite_infection::menu_rate {

namespace {

constexpr auto tick_steps = static_cast<std::uint32_t>(frame_branch::updates_per_frame);

constexpr network_pump::Layout network_pump{
    .pump_call{0x1BD5, {0xE8, 0x46, 0x16, 0x0E, 0x00}},
    .pump{0xE3220},
};
constexpr CodeSite matching_update_call{0x1BDF, {0xE8, 0x6C, 0x17, 0x0B, 0x00}};
constexpr std::uintptr_t after_matching_update_call = 0x1BE4;

constexpr double sound_fade_step_per_update = 0.01111000031232834 / 2.0;
constexpr game::ConstantOperand sound_fade_step{{0xD486F, {0x05, 0xC0, 0x7F, 0x15, 0x10}}, &sound_fade_step_per_update};
constexpr CodeSite tower_led_step_compare{0xE1869, {0x38, 0x56, 0x11, 0x7E, 0x2F}};

constexpr std::array button_repeat_polls{
    game::CodePatch{{0xDEB86, {0x83, 0xF8, 0x12, 0x72, 0x12}}, {0x83, 0xF8, 0x24, 0x72, 0x12}},
    game::CodePatch{{0xDEB8B, {0x83, 0xC0, 0xEE, 0x33, 0xD2}}, {0x83, 0xC0, 0xDC, 0x33, 0xD2}},
    game::CodePatch{{0xDEB90, {0xB9, 0x0C, 0x00, 0x00, 0x00}}, {0xB9, 0x18, 0x00, 0x00, 0x00}},
};

constexpr CodeSite key_hold_ageing{0xD7A60, {0xB8, 0x5C, 0x35, 0xBD, 0x15}};
constexpr CodeSite matching_pump_call{0x8A3EB, {0xE8, 0xC0, 0xC1, 0x00, 0x00}};
constexpr game::Function<char(__cdecl*)()> matching_pump{0x965B0};
constexpr CodeSite card_unit_poll_body{0xDDE49, {0x8D, 0x46, 0x12, 0x8D, 0x4E}};
constexpr std::uintptr_t card_unit_poll_done = 0xDE278;
constexpr CodeSite credit_process_update{0x54A0, {0x53, 0x56, 0xE8, 0xB9, 0xBC}};

safetyhook::MidHook g_tower_led_step_hook;
safetyhook::InlineHook g_key_hold_ageing_hook;
safetyhook::MidHook g_matching_update_hook;
safetyhook::MidHook g_card_unit_poll_hook;
safetyhook::InlineHook g_credit_process_update_hook;
char g_matching_pump_result = 0;

void __cdecl hooked_key_hold_ageing()
{
    if (machine_handover::frame_start(frame_loop::updates())) {
        g_key_hold_ageing_hook.ccall<void>();
    }
}

void on_matching_update_call(safetyhook::Context& context)
{
    if (!machine_handover::frame_start(frame_loop::updates())) {
        context.eip = game::address(after_matching_update_call);
    }
}

char __cdecl pump_matching_once_per_frame()
{
    if (machine_handover::frame_start(frame_loop::updates())) {
        g_matching_pump_result = matching_pump.get()();
    }
    return g_matching_pump_result;
}

void refresh_keypad_presses(std::uintptr_t device)
{
    namespace card_unit = layout::CCardUnitDevice;
    if (layout::CIODeviceBase::started.get(device) == 0 || card_unit::reader_initialized.get(device) == 0) {
        return;
    }
    card_unit::keys_pressed.set(
        device, keypad_presses(card_unit::keys_held.get(device), card_unit::keys_at_last_poll.get(device)));
}

void on_card_unit_poll_body(safetyhook::Context& ctx)
{
    if (!machine_handover::frame_start(frame_loop::updates())) {
        refresh_keypad_presses(ctx.esi);
        ctx.eip = game::address(card_unit_poll_done);
    }
}

void __fastcall hooked_credit_process_update(std::uintptr_t process, void*)
{
    if (machine_handover::frame_start(frame_loop::updates())) {
        g_credit_process_update_hook.thiscall<void>(process);
    }
}

void on_tower_led_step_compare(safetyhook::Context& ctx)
{
    const std::uint32_t frames = ctx.edx & units::low_byte_mask;
    ctx.edx = (ctx.edx & ~units::low_byte_mask) | ((frames * tick_steps + 1U) & units::low_byte_mask);
}

bool all_sites_match()
{
    for (const game::CodePatch& patch : button_repeat_polls) {
        if (!game::matches(patch.site)) {
            return false;
        }
    }
    return game::matches(sound_fade_step.site) && game::matches(tower_led_step_compare)
        && game::matches(key_hold_ageing) && game::matches(matching_pump_call) && game::matches(matching_update_call)
        && game::matches(card_unit_poll_body) && game::matches(credit_process_update);
}

}

bool install()
{
    if (!all_sites_match()) {
        return false;
    }
    game::patch_all(button_repeat_polls);
    game::patch_constant_operand(sound_fade_step);
    g_tower_led_step_hook = game::mid_hook_at(tower_led_step_compare, on_tower_led_step_compare);
    g_key_hold_ageing_hook = game::inline_hook_at(key_hold_ageing, &hooked_key_hold_ageing);
    g_matching_update_hook = game::mid_hook_at(matching_update_call, on_matching_update_call);
    g_card_unit_poll_hook = game::mid_hook_at(card_unit_poll_body, on_card_unit_poll_body);
    g_credit_process_update_hook = game::inline_hook_at(credit_process_update, &hooked_credit_process_update);
    const bool hooked = g_tower_led_step_hook && g_key_hold_ageing_hook && g_matching_update_hook
        && g_card_unit_poll_hook && g_credit_process_update_hook
        && game::redirect_call(matching_pump_call, &pump_matching_once_per_frame);
    return network_pump::install(network_pump, frame_loop::updates) && hooked;
}

}
