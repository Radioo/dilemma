#include "games/infinite_infection/frame_loop.h"

#include "features/afp_frame_writes.h"
#include "features/afp_layer_interp.h"
#include "features/machine_handover.h"
#include "features/picture_pace.h"
#include "games/infinite_infection/state_frames.h"
#include "hook/game_log.h"
#include "hook/game_module.h"

#include <array>
#include <cstdint>
#include <optional>

namespace dilemma::infinite_infection::frame_loop {

namespace {

constexpr CodeSite pass_start{0x1B70, {0xE8, 0xDB, 0x73, 0x0D, 0x00}};
constexpr CodeSite display_chosen{0x1356, {0x84, 0xDB, 0x74, 0x0C, 0xC7}};
constexpr CodeSite limiter_wait{0x1EED, {0xE8, 0x8E, 0x71, 0x0C, 0x00}};
constexpr std::uintptr_t limiter_wait_skip = 0x1EF2;
constexpr CodeSite before_present{0x1F2A, {0x8B, 0x08, 0x8B, 0x51, 0x44}};
constexpr std::uintptr_t present_skip = 0x1F3A;
constexpr game::Global<D3DPRESENT_PARAMETERS> present_parameters{0x1880E0};
constexpr game::Global<std::int64_t> limiter_period{0x190D48};
constexpr game::Global<std::uint8_t> half_rate{0x5BD34A6};
constexpr game::Global<std::uint8_t> gameplay{0x51A7999};
constexpr std::array required_sites{pass_start, display_chosen, limiter_wait, before_present};
constexpr std::int64_t half_rate_limiter_periods = 2;
constexpr int updates_per_game_step = 2;

struct State {
    PicturePace pace;
    std::uint64_t updates = 0;
};

std::optional<State> g_state;
safetyhook::MidHook g_pass_start_hook;
safetyhook::MidHook g_display_chosen_hook;
safetyhook::InlineHook g_afp_render_hook;
safetyhook::MidHook g_limiter_hook;
safetyhook::MidHook g_before_present_hook;

void on_display_chosen(safetyhook::Context&)
{
    State& state = *g_state;
    auto parameters = present_parameters.get();
    if (state.pace.set_up(parameters)) {
        present_parameters.set(parameters);
    }
}

std::int64_t game_step_period(float dt, std::int64_t frequency)
{
    if (gameplay.get() != 0) {
        return static_cast<std::int64_t>(static_cast<double>(dt) * static_cast<double>(frequency));
    }
    return limiter_period.get() * (half_rate.get() != 0 ? half_rate_limiter_periods : 1);
}

int __cdecl hooked_afp_do_render(float dt, int mode, int flags)
{
    game_log::on_game_thread();
    State& state = *g_state;
    state.pace.start_update(game_step_period(dt, state.pace.frequency()) / updates_per_game_step);
    if (!machine_handover::frame_start(state.updates)) {
        return 0;
    }
    afp_frame_writes::start_frame();
    afp_layer_interp::frame_advanced(dt);
    return g_afp_render_hook.ccall<int>(dt, mode, flags);
}

void on_pass_start(safetyhook::Context&)
{
    State& state = *g_state;
    ++state.updates;
    state_frames::start_update(state.updates);
}

void on_limiter_wait(safetyhook::Context& ctx)
{
    ctx.eip = game::address(limiter_wait_skip);
}

void on_before_present(safetyhook::Context& ctx)
{
    State& state = *g_state;
    const bool frame_start = machine_handover::frame_start(state.updates);
    if (!state.pace.present(frame_start ? Picture::of_the_frame : Picture::between_frames)) {
        ctx.eip = game::address(present_skip);
    }
}

}

std::uint64_t updates()
{
    return g_state ? g_state->updates : 0;
}

bool install(HMODULE libafp)
{
    if (game::export_of<decltype(&hooked_afp_do_render)>(libafp, "afp_do_render") == nullptr) {
        return false;
    }
    for (const CodeSite& site : required_sites) {
        if (!game::matches(site)) {
            return false;
        }
    }
    g_state.emplace();
    g_pass_start_hook = game::mid_hook_at(pass_start, on_pass_start);
    g_display_chosen_hook = game::mid_hook_at(display_chosen, on_display_chosen);
    g_limiter_hook = game::mid_hook_at(limiter_wait, on_limiter_wait);
    g_before_present_hook = game::mid_hook_at(before_present, on_before_present);
    g_afp_render_hook = game::inline_hook_export(libafp, "afp_do_render", &hooked_afp_do_render);
    return g_afp_render_hook && g_pass_start_hook;
}

}
