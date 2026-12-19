#include "games/booth/menu_rate.h"
#include "core/units.h"
#include "features/frame_branch.h"

#include "core/keypad_presses.h"
#include "core/menu_ticks.h"
#include "features/knob_input.h"
#include "features/machine_handover.h"
#include "features/network_pump.h"
#include "games/booth/frame_loop.h"
#include "games/booth/game_layout.h"
#include "hook/game_module.h"

#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>

namespace dilemma::booth::menu_rate {

namespace {

constexpr auto tick_steps = static_cast<std::uint32_t>(frame_branch::updates_per_frame);

constexpr CodeSite warning_scene_update{0x34C80, {0x51, 0x57, 0x8B, 0xF9, 0x8B}};
constexpr CodeSite preview_countdown{0x4B330, {0x83, 0xEC, 0x0C, 0x53, 0x8B}};
constexpr CodeSite matching_wait_update{0x5C670, {0x55, 0x8B, 0xEC, 0x83, 0xE4}};
constexpr CodeSite matching_update_call{0x1C36, {0xE8, 0x25, 0x8D, 0x06, 0x00}};
constexpr std::uintptr_t after_matching_update_call = 0x1C3B;
constexpr CodeSite key_hold_ageing{0x7C600, {0xB8, 0x14, 0x30, 0x43, 0x15}};
constexpr CodeSite card_unit_poll_body{0x816B9, {0x8D, 0x46, 0x12, 0x50, 0x0F}};
constexpr std::uintptr_t card_unit_poll_done = 0x81AFE;
constexpr CodeSite credit_process_update{0x5440, {0x53, 0x56, 0xE8, 0xD9, 0xF0}};
constexpr CodeSite warning_state_dispatch{0x34D95, {0x83, 0xF8, 0x14, 0x0F, 0x87}};
constexpr std::uintptr_t warning_state_dispatch_done = 0x34E95;
constexpr network_pump::Layout network_pump{
    .pump_call{0x1C2C, {0xE8, 0x3F, 0x4A, 0x08, 0x00}},
    .pump{0x86670},
};
constexpr CodeSite tower_led_step_compare{0x84C29, {0x38, 0x56, 0x11, 0x7E, 0x2F}};
constexpr CodeSite appeal_card_scroll{0x365D4, {0xDB, 0x87, 0xFC, 0x31, 0x00}};
constexpr std::uintptr_t appeal_card_scroll_done = 0x3663E;

constexpr std::array music_select_doubled_frames{
    game::CodePatch{{0x457B6, {0x00, 0x07, 0x00, 0x00, 0x00}}, {0x00, 0x0E, 0x00, 0x00, 0x00}},
    game::CodePatch{{0x48737, {0x00, 0x01, 0x00, 0x00, 0x00}}, {0x00, 0x02, 0x00, 0x00, 0x00}},
    game::CodePatch{{0x48CE6, {0x00, 0x1E, 0x00, 0x00, 0x00}}, {0x00, 0x3B, 0x00, 0x00, 0x00}},
    game::CodePatch{{0x4924F, {0x00, 0x1E, 0x00, 0x00, 0x00}}, {0x00, 0x3C, 0x00, 0x00, 0x00}},
    game::CodePatch{{0x49B37, {0x00, 0x31, 0x00, 0x00, 0x00}}, {0x00, 0x62, 0x00, 0x00, 0x00}},
};

constexpr std::array button_repeat_polls{
    game::CodePatch{{0x823E6, {0x83, 0xF8, 0x12, 0x72, 0x12}}, {0x83, 0xF8, 0x24, 0x72, 0x12}},
    game::CodePatch{{0x823EB, {0x83, 0xC0, 0xEE, 0x33, 0xD2}}, {0x83, 0xC0, 0xDC, 0x33, 0xD2}},
    game::CodePatch{{0x823F0, {0xB9, 0x0C, 0x00, 0x00, 0x00}}, {0xB9, 0x18, 0x00, 0x00, 0x00}},
};

constexpr std::array sort_arc_halved_steps{
    game::CodePatch{{0x43D09, {0xA8, 0x01, 0x00, 0x00, 0x14}}, {0xA8, 0x01, 0x00, 0x00, 0x0A}},
    game::CodePatch{{0x43FA7, {0xB9, 0x05, 0x00, 0x00, 0x00}}, {0xB9, 0x0A, 0x00, 0x00, 0x00}},
    game::CodePatch{{0x43FCC, {0x83, 0xF8, 0x05, 0x0F, 0x82}}, {0x83, 0xF8, 0x0A, 0x0F, 0x82}},
    game::CodePatch{{0x44016, {0x83, 0xF8, 0x05, 0x0F, 0x82}}, {0x83, 0xF8, 0x0A, 0x0F, 0x82}},
    game::CodePatch{{0x44081, {0x83, 0x7F, 0x38, 0x08, 0x76}}, {0x83, 0x7F, 0x38, 0x11, 0x76}},
    game::CodePatch{{0x441F0, {0x83, 0xC0, 0x0C, 0x50, 0x8B}}, {0x83, 0xC0, 0x06, 0x50, 0x8B}},
    game::CodePatch{{0x442B5, {0x83, 0xC0, 0x0C, 0x50, 0x8B}}, {0x83, 0xC0, 0x06, 0x50, 0x8B}},
    game::CodePatch{{0x442E4, {0x83, 0xC0, 0x0C, 0x50, 0x8B}}, {0x83, 0xC0, 0x06, 0x50, 0x8B}},
    game::CodePatch{{0x44804, {0x83, 0xE2, 0x07, 0x03, 0xC2}}, {0x83, 0xE2, 0x0F, 0x03, 0xC2}},
    game::CodePatch{{0x44809, {0xC1, 0xF8, 0x03, 0x03, 0xC6}}, {0xC1, 0xF8, 0x04, 0x03, 0xC6}},
    game::CodePatch{{0x44FC1, {0x83, 0xE8, 0x0C, 0x50, 0x8B}}, {0x83, 0xE8, 0x06, 0x50, 0x8B}},
    game::CodePatch{{0x44FE2, {0xBF, 0x04, 0x00, 0x00, 0x00}}, {0xBF, 0x08, 0x00, 0x00, 0x00}},
    game::CodePatch{{0x45007, {0x83, 0xFE, 0x04, 0x72, 0x43}}, {0x83, 0xFE, 0x08, 0x72, 0x43}},
};

constexpr double wheel_slide_updates = 60.0;
constexpr double sort_fade_updates = 10.0;
constexpr double sort_blink_step = 0.125;

constexpr double sound_fade_step_per_update = 0.01111000031232834 / 2.0;
constexpr game::ConstantOperand sound_fade_step_operand{
    {0x7948F, {0x05, 0xE8, 0xF9, 0x0D, 0x10}}, &sound_fade_step_per_update};

constexpr std::array doubled_constant_operands{
    game::ConstantOperand{{0x4A0E1, {0x05, 0xC0, 0xF9, 0x0D, 0x10}}, &wheel_slide_updates},
    game::ConstantOperand{{0x4A251, {0x05, 0xC0, 0xF9, 0x0D, 0x10}}, &wheel_slide_updates},
    game::ConstantOperand{{0x43FC1, {0x35, 0xA8, 0xFA, 0x0D, 0x10}}, &sort_fade_updates},
    game::ConstantOperand{{0x4400B, {0x35, 0xA8, 0xFA, 0x0D, 0x10}}, &sort_fade_updates},
    game::ConstantOperand{{0x44FFC, {0x0D, 0x70, 0xFB, 0x0D, 0x10}}, &sort_blink_step},
};

constexpr CodeSite sort_intro_length_store{0x439C3, {0xA3, 0xA8, 0x66, 0x0F, 0x10}};
constexpr CodeSite sort_outro_length_store{0x43A04, {0x89, 0x3D, 0xAC, 0x66, 0x0F}};

constexpr CodeSite music_select_animation_wait{0x48A75, {0x89, 0x93, 0xC0, 0x05, 0x00}};
constexpr CodeSite wheel_knob_delta{0x4617E, {0x0F, 0xB7, 0xC0, 0x66, 0x3B}};
constexpr CodeSite wheel_knob_rest{0x46186, {0x89, 0xBD, 0x20, 0x04, 0x00}};
constexpr std::uintptr_t wheel_knob_rest_skipped = 0x4618C;
constexpr CodeSite wheel_selecting{0x46316, {0xE8, 0x05, 0xE2, 0x03, 0x00}};
constexpr CodeSite wheel_decision{0x464A6, {0x66, 0x83, 0xFE, 0x0A, 0x7C}};
constexpr std::uintptr_t wheel_step_next = 0x46551;
constexpr std::uintptr_t wheel_step_previous = 0x465C6;
constexpr std::uintptr_t difficulty_up = 0x46612;
constexpr std::uintptr_t difficulty_down = 0x46634;
constexpr std::uintptr_t wheel_idle = 0x4663F;

namespace cMusicSelect {
constexpr Field<std::int32_t> knob_motion{0x420};
constexpr Field<std::int32_t> state{0x538};
constexpr Field<std::int32_t> step_frames{0x5C8};
constexpr Field<std::int32_t> difficulty{0x5CC};
}

namespace music_select_state {
constexpr std::int32_t selecting = 4;
constexpr std::int32_t stepping_back = 6;
}

constexpr std::int32_t hardest_difficulty = 2;
constexpr int flick_quarters_per_frame = 10;
constexpr std::int32_t steady_turn_quarters = 30;
constexpr std::int32_t fast_turn_quarters = 100;
constexpr std::int32_t updates_per_stock_frame = 2;
constexpr std::int32_t flick_step_frames = 1;
constexpr std::int32_t fast_step_frames = 3;
constexpr std::int32_t steady_step_frames = 5;
constexpr std::int32_t slow_step_frames = 7;

namespace CWarningScene {
constexpr Field<std::uintptr_t> state{0x78};
}

namespace warning_state {
constexpr Field<std::int32_t> id{0x00};
}

namespace CAppealCardSelectScene {
constexpr Field<std::int32_t> target{0x31FC};
constexpr Field<float> scroll{0x3200};
}

namespace globals {
constexpr game::Global<double> scroll_keep_weight{0xDFDC8};
constexpr game::Global<double> scroll_snap_distance{0xDFE08};
}

safetyhook::InlineHook g_preview_countdown_hook;
safetyhook::InlineHook g_matching_wait_update_hook;
char g_matching_wait_result = 0;
safetyhook::MidHook g_matching_update_hook;
safetyhook::InlineHook g_key_hold_ageing_hook;
safetyhook::MidHook g_card_unit_poll_hook;
safetyhook::InlineHook g_credit_process_update_hook;
safetyhook::InlineHook g_warning_scene_update_hook;
safetyhook::MidHook g_warning_state_dispatch_hook;
std::uint64_t g_warning_state_due = 0;
safetyhook::MidHook g_appeal_card_scroll_hook;
safetyhook::MidHook g_animation_wait_hook;
safetyhook::MidHook g_sort_intro_length_hook;
safetyhook::MidHook g_sort_outro_length_hook;
safetyhook::MidHook g_wheel_knob_delta_hook;
safetyhook::MidHook g_wheel_knob_rest_hook;
std::int16_t g_wheel_delta = 0;
std::int16_t g_previous_wheel_delta = 0;
safetyhook::MidHook g_wheel_selecting_hook;
safetyhook::MidHook g_wheel_decision_hook;
int g_wheel_steps = 0;
bool g_wheel_decision_due = false;
safetyhook::MidHook g_tower_led_step_hook;

std::int32_t warning_state_id(std::uintptr_t scene)
{
    const std::uintptr_t state = CWarningScene::state.get(scene);
    return state != 0 ? warning_state::id.get(state) : -1;
}

void __stdcall hooked_preview_countdown(std::uintptr_t scene)
{
    if (machine_handover::frame_start(frame_loop::updates())) {
        g_preview_countdown_hook.stdcall<void>(scene);
    }
}

char __cdecl hooked_matching_wait_update()
{
    if (machine_handover::frame_start(frame_loop::updates())) {
        g_matching_wait_result = g_matching_wait_update_hook.ccall<char>();
    }
    return g_matching_wait_result;
}

void on_matching_update_call(safetyhook::Context& ctx)
{
    if (!machine_handover::frame_start(frame_loop::updates())) {
        ctx.eip = game::address(after_matching_update_call);
    }
}

void __cdecl hooked_key_hold_ageing()
{
    if (machine_handover::frame_start(frame_loop::updates())) {
        g_key_hold_ageing_hook.ccall<void>();
    }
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

int __fastcall hooked_warning_scene_update(std::uintptr_t scene, void*, int a, int b)
{
    const std::uintptr_t state = CWarningScene::state.get(scene);
    const std::int32_t id = warning_state_id(scene);
    const int result = g_warning_scene_update_hook.thiscall<int>(scene, a, b);
    if (CWarningScene::state.get(scene) != state || warning_state_id(scene) != id) {
        g_warning_state_due = machine_handover::next_frame_start_after(frame_loop::updates());
    }
    return result;
}

void on_warning_state_dispatch(safetyhook::Context& ctx)
{
    if (frame_loop::updates() < g_warning_state_due) {
        ctx.eip = game::address(warning_state_dispatch_done);
    }
}

void on_tower_led_step_compare(safetyhook::Context& ctx)
{
    const std::uint32_t frames = ctx.edx & units::low_byte_mask;
    ctx.edx = (ctx.edx & ~units::low_byte_mask) | ((frames * tick_steps + 1U) & units::low_byte_mask);
}

void on_appeal_card_scroll(safetyhook::Context& ctx)
{
    const std::uintptr_t scene = ctx.edi;
    const auto target = static_cast<double>(CAppealCardSelectScene::target.get(scene));
    const double scroll = CAppealCardSelectScene::scroll.get(scene);
    const double keep = std::sqrt(globals::scroll_keep_weight.get());
    const double next = target + (scroll - target) * keep;
    const bool close = std::fabs(next - target) < globals::scroll_snap_distance.get();
    CAppealCardSelectScene::scroll.set(scene, static_cast<float>(close ? target : next));
    ctx.eip = game::address(appeal_card_scroll_done);
}

void on_music_select_animation_wait(safetyhook::Context& ctx)
{
    ctx.edx *= 2;
}

void on_wheel_knob_delta(safetyhook::Context& ctx)
{
    g_previous_wheel_delta = g_wheel_delta;
    g_wheel_delta = static_cast<std::int16_t>(ctx.eax & units::low_word_mask);
    const std::int32_t state = cMusicSelect::state.get(ctx.ebp);
    const bool decision_skipped = g_wheel_decision_due;
    g_wheel_decision_due = false;
    if (decision_skipped || state < music_select_state::selecting || state > music_select_state::stepping_back) {
        g_wheel_steps = 0;
    }
    if (state < music_select_state::selecting || state > music_select_state::stepping_back) {
        return;
    }
    const int ticks = accelerated_ticks(knob_input::menu_ticks(1, knob_input::TickSize::degrees30));
    g_wheel_steps = g_wheel_steps * ticks < 0 ? ticks : g_wheel_steps + ticks;
}

std::int32_t wheel_step_frames(int quarter, std::int32_t knob_motion)
{
    if (std::abs(quarter) >= flick_quarters_per_frame) {
        return flick_step_frames;
    }
    const std::int32_t motion = std::abs(knob_motion);
    if (motion < steady_turn_quarters) {
        return slow_step_frames;
    }
    return motion < fast_turn_quarters ? steady_step_frames : fast_step_frames;
}

void on_wheel_selecting(safetyhook::Context&)
{
    g_wheel_decision_due = true;
}

void on_wheel_decision(safetyhook::Context& ctx)
{
    g_wheel_decision_due = false;
    const std::uintptr_t select = ctx.ebp;
    if (g_wheel_steps != 0) {
        const int quarter = static_cast<std::int16_t>(ctx.esi & 0xFFFF);
        cMusicSelect::step_frames.set(
            select, updates_per_stock_frame * wheel_step_frames(quarter, cMusicSelect::knob_motion.get(select)));
        const bool next = g_wheel_steps > 0;
        g_wheel_steps += next ? -1 : 1;
        ctx.eip = game::address(next ? wheel_step_next : wheel_step_previous);
        return;
    }
    const int difficulty_ticks = knob_input::menu_ticks(0, knob_input::TickSize::degrees45);
    const std::int32_t difficulty = cMusicSelect::difficulty.get(select);
    if (difficulty_ticks > 0 && difficulty < hardest_difficulty) {
        ctx.eip = game::address(difficulty_up);
    } else if (difficulty_ticks < 0 && difficulty > 0) {
        ctx.eip = game::address(difficulty_down);
    } else {
        ctx.eip = game::address(wheel_idle);
    }
}

void on_wheel_knob_rest(safetyhook::Context& ctx)
{
    if (g_previous_wheel_delta != 0) {
        ctx.eip = game::address(wheel_knob_rest_skipped);
    }
}

void on_sort_intro_length_store(safetyhook::Context& ctx)
{
    ctx.eax *= 2;
}

void on_sort_outro_length_store(safetyhook::Context& ctx)
{
    ctx.edi *= 2;
}

void install_music_select_doubled_frames()
{
    game::patch_all(music_select_doubled_frames);
    game::patch_all(sort_arc_halved_steps);
    game::patch_all(doubled_constant_operands);
    g_preview_countdown_hook = game::inline_hook_at(preview_countdown, &hooked_preview_countdown);
    g_sort_intro_length_hook = game::mid_hook_at(sort_intro_length_store, on_sort_intro_length_store);
    g_sort_outro_length_hook = game::mid_hook_at(sort_outro_length_store, on_sort_outro_length_store);
    g_animation_wait_hook = game::mid_hook_at(music_select_animation_wait, on_music_select_animation_wait);
    g_wheel_knob_delta_hook = game::mid_hook_at(wheel_knob_delta, on_wheel_knob_delta);
    g_wheel_knob_rest_hook = game::mid_hook_at(wheel_knob_rest, on_wheel_knob_rest);
    g_wheel_selecting_hook = game::mid_hook_at(wheel_selecting, on_wheel_selecting);
    g_wheel_decision_hook = game::mid_hook_at(wheel_decision, on_wheel_decision);
}

}

void install()
{
    g_warning_scene_update_hook = game::inline_hook_at(warning_scene_update, &hooked_warning_scene_update);
    g_warning_state_dispatch_hook = game::mid_hook_at(warning_state_dispatch, on_warning_state_dispatch);
    g_card_unit_poll_hook = game::mid_hook_at(card_unit_poll_body, on_card_unit_poll_body);
    g_credit_process_update_hook = game::inline_hook_at(credit_process_update, &hooked_credit_process_update);
    g_matching_wait_update_hook = game::inline_hook_at(matching_wait_update, &hooked_matching_wait_update);
    g_matching_update_hook = game::mid_hook_at(matching_update_call, on_matching_update_call);
    g_key_hold_ageing_hook = game::inline_hook_at(key_hold_ageing, &hooked_key_hold_ageing);
    game::patch_constant_operand(sound_fade_step_operand);
    network_pump::install(network_pump, frame_loop::updates);
    g_tower_led_step_hook = game::mid_hook_at(tower_led_step_compare, on_tower_led_step_compare);
    g_appeal_card_scroll_hook = game::mid_hook_at(appeal_card_scroll, on_appeal_card_scroll);
    install_music_select_doubled_frames();
    game::patch_all(button_repeat_polls);
}

}
