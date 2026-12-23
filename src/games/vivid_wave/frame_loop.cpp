#include "games/vivid_wave/frame_loop.h"

#include "features/afp_layer_interp.h"
#include "features/machine_handover.h"
#include "features/picture_pace.h"
#include "games/vivid_wave/second_update.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>

namespace dilemma::vivid_wave::frame_loop {

namespace {

struct Skip {
    CodeSite start;
    std::uintptr_t after;
};

constexpr CodeSite pass_start{0x5C61A0, {0xE8, 0xEB, 0x17, 0x03, 0x00}};
constexpr Skip frame_work{{0x5C61FF, {0x0F, 0x28, 0x05, 0x8A, 0x1E}}, 0x5C6532};
constexpr CodeSite afp_advance{0x5C62A6, {0x45, 0x33, 0xC0, 0x0F, 0x28}};
constexpr std::uintptr_t render = 0x5C6484;
constexpr CodeSite screens_draw{0x5C487A, {0xE8, 0x31, 0xEF, 0x06, 0x00}};
constexpr Skip screen_messages{{0x5C4A11, {0xE8, 0x2A, 0xEF, 0x06, 0x00}}, 0x5C4A16};
constexpr Skip after_present{{0x5C4ADC, {0xE8, 0x8F, 0xAB, 0xF7, 0xFF}}, 0x5C4AE1};
constexpr Skip jacket_loader{{0x5C6498, {0x0F, 0x28, 0x05, 0xE1, 0x1B}}, 0x5C64D2};
constexpr CodeSite display_chosen{0x5C5949, {0x8B, 0x55, 0x78, 0x48, 0x8D}};
constexpr Skip limiter_wait{{0x5C4A60, {0xE8, 0x3B, 0x1B, 0x05, 0x00}}, 0x5C4A65};
constexpr Skip present{{0x5C4A96, {0x48, 0x8B, 0x4F, 0x78, 0x48}}, 0x5C4ADC};
constexpr std::array sites{pass_start, frame_work.start, afp_advance, screens_draw, screen_messages.start,
    display_chosen, limiter_wait.start, present.start, after_present.start, jacket_loader.start};

constexpr Field<D3DDISPLAYMODEEX> display_mode_in_setup{0xD8};
constexpr Field<D3DPRESENT_PARAMETERS> present_parameters_in_setup{0xF0};
constexpr game::Global<std::int64_t> limiter_period{0xF50CC0};
constexpr int updates_per_game_step = 2;
constexpr std::uint64_t update_before_first_frame_start = 1;

struct State {
    PicturePace pace;
    std::uint64_t updates = update_before_first_frame_start;
};

std::optional<State> g_state;
safetyhook::MidHook g_pass_start_hook;
safetyhook::MidHook g_frame_work_hook;
safetyhook::MidHook g_afp_advance_hook;
safetyhook::MidHook g_screens_draw_hook;
safetyhook::MidHook g_screen_messages_hook;
safetyhook::MidHook g_after_present_hook;
safetyhook::MidHook g_jacket_loader_hook;
safetyhook::MidHook g_display_chosen_hook;
safetyhook::MidHook g_limiter_hook;
safetyhook::MidHook g_present_hook;

void on_pass_start(safetyhook::Context&)
{
    game_log::on_game_thread();
    State& state = *g_state;
    ++state.updates;
    state.pace.start_update(limiter_period.get() / updates_per_game_step);
    if (machine_handover::frame_start(updates())) {
        second_update::start_frame();
    }
}

void on_frame_work(safetyhook::Context& ctx)
{
    const State& state = *g_state;
    if (machine_handover::frame_start(updates())) {
        return;
    }
    second_update::move();
    if (second_update::draws()) {
        ctx.rip = game::address(render);
        return;
    }
    state.pace.wait();
    ctx.rip = game::address(frame_work.after);
}

void on_afp_advance(safetyhook::Context& ctx)
{
    afp_layer_interp::frame_advanced(ctx.xmm6.f32[0]);
}

void on_screens_draw(safetyhook::Context&)
{
    if (machine_handover::frame_start(updates())) {
        second_update::frame_moved();
    }
}

void on_screen_messages(safetyhook::Context& ctx)
{
    if (machine_handover::frame_start(updates())) {
        second_update::frame_displayed(ctx.rcx);
        return;
    }
    second_update::after_display();
    ctx.rip = game::address(screen_messages.after);
}

template <const Skip& Step> void on_frame_start_step(safetyhook::Context& ctx)
{
    if (!machine_handover::frame_start(updates())) {
        ctx.rip = game::address(Step.after);
    }
}

void on_display_chosen(safetyhook::Context& ctx)
{
    State& state = *g_state;
    auto parameters = present_parameters_in_setup.get(ctx.rbp);
    if (!state.pace.set_up(parameters)) {
        return;
    }
    present_parameters_in_setup.set(ctx.rbp, parameters);
    auto mode = display_mode_in_setup.get(ctx.rbp);
    mode.RefreshRate = parameters.FullScreen_RefreshRateInHz;
    display_mode_in_setup.set(ctx.rbp, mode);
}

void on_limiter_wait(safetyhook::Context& ctx)
{
    ctx.rip = game::address(limiter_wait.after);
}

void on_present(safetyhook::Context& ctx)
{
    State& state = *g_state;
    const bool frame_start = machine_handover::frame_start(state.updates);
    if (!state.pace.present(frame_start ? Picture::of_the_frame : Picture::between_frames)) {
        ctx.rip = game::address(present.after);
    }
}

}

std::uint64_t updates()
{
    return g_state ? g_state->updates : 0;
}

bool install()
{
    if (!std::ranges::all_of(sites, [](const CodeSite& site) { return game::matches(site); })) {
        return false;
    }
    g_state.emplace();
    g_display_chosen_hook = game::mid_hook_at(display_chosen, on_display_chosen);
    g_frame_work_hook = game::mid_hook_at(frame_work.start, on_frame_work);
    g_afp_advance_hook = game::mid_hook_at(afp_advance, on_afp_advance);
    g_screens_draw_hook = game::mid_hook_at(screens_draw, on_screens_draw);
    g_screen_messages_hook = game::mid_hook_at(screen_messages.start, on_screen_messages);
    g_after_present_hook = game::mid_hook_at(after_present.start, on_frame_start_step<after_present>);
    g_jacket_loader_hook = game::mid_hook_at(jacket_loader.start, on_frame_start_step<jacket_loader>);
    g_limiter_hook = game::mid_hook_at(limiter_wait.start, on_limiter_wait);
    g_present_hook = game::mid_hook_at(present.start, on_present);
    g_pass_start_hook = game::mid_hook_at(pass_start, on_pass_start);
    return g_pass_start_hook && g_frame_work_hook && g_present_hook && g_limiter_hook && g_display_chosen_hook;
}

}
