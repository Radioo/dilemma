#include "games/gravity_wars/frame_loop.h"

#include "core/tick_grid.h"
#include "features/afp_layer_interp.h"
#include "features/machine_handover.h"
#include "games/gravity_wars/second_update.h"
#include "hook/game_log.h"
#include "hook/game_module.h"
#include "hook/qpc_wait.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <utility>

namespace dilemma::gravity_wars::frame_loop {

namespace {

struct FrameStartWork {
    CodeSite start;
    std::uintptr_t after;
    void (*frame_start)(std::uintptr_t screens);
    second_update::GameWork (*second_update)();
};

constexpr CodeSite pass_start{0x1CD6, {0xE8, 0x75, 0x92, 0x1B, 0x00}};
constexpr std::array frame_start_work{
    FrameStartWork{{0x1D17, {0xE8, 0xB4, 0x05, 0x15, 0x00}}, 0x1D37, nullptr, nullptr},
    FrameStartWork{{0x1D4E, {0xB8, 0x58, 0xC2, 0x28, 0x18}}, 0x1E53, nullptr, second_update::move},
    FrameStartWork{{0x1F60, {0xE8, 0x8B, 0x20, 0x1B, 0x00}}, 0x1F65, second_update::frame_moved, second_update::draw},
    FrameStartWork{
        {0x1FF0, {0xE8, 0xFB, 0x20, 0x1B, 0x00}}, 0x1FF5, second_update::frame_displayed, second_update::after_display},
};
constexpr CodeSite after_present_interval_set{0x13E6, {0x84, 0xDB, 0x74, 0x0C, 0xC7}};
constexpr CodeSite limiter_wait{0x203D, {0xE8, 0x2E, 0xFB, 0x19, 0x00}};
constexpr std::uintptr_t limiter_wait_skip = 0x2042;
constexpr CodeSite before_present{0x207A, {0x8B, 0x08, 0x8B, 0x51, 0x44}};
constexpr std::uintptr_t present_skip = 0x208A;
constexpr game::Global<std::uint32_t> present_interval{0x316374};
constexpr game::Global<std::int64_t> limiter_period{0x31DFC0};
constexpr game::Global<std::uint8_t> gameplay{0x813871E};
constexpr std::uint32_t present_immediately = 0x80000000;
constexpr std::array required_sites{pass_start, after_present_interval_set, limiter_wait, before_present};
constexpr int updates_per_game_step = 2;
constexpr std::uint64_t update_before_first_frame_start = 1;

struct State {
    TickGrid grid;
    QpcWait wait;
    std::uint64_t updates = update_before_first_frame_start;
};

std::optional<State> g_state;
safetyhook::MidHook g_pass_start_hook;
std::array<safetyhook::MidHook, frame_start_work.size()> g_frame_start_work_hooks;
safetyhook::MidHook g_present_interval_hook;
safetyhook::InlineHook g_afp_render_hook;
safetyhook::MidHook g_limiter_hook;
safetyhook::MidHook g_before_present_hook;

void on_present_interval_set(safetyhook::Context&)
{
    present_interval.set(present_immediately);
}

std::int64_t game_step_period(float dt, std::int64_t frequency)
{
    if (gameplay.get() != 0) {
        return static_cast<std::int64_t>(static_cast<double>(dt) * static_cast<double>(frequency));
    }
    return limiter_period.get();
}

int __cdecl hooked_afp_do_render(float dt, int mode, int flags)
{
    game_log::on_game_thread();
    State& state = *g_state;
    const std::int64_t frequency = state.wait.frequency();
    state.grid.start_tick(QpcWait::now(), game_step_period(dt, frequency) / updates_per_game_step, frequency);
    if (!machine_handover::frame_start(state.updates)) {
        return 0;
    }
    afp_layer_interp::frame_advanced(dt);
    return g_afp_render_hook.ccall<int>(dt, mode, flags);
}

void on_pass_start(safetyhook::Context&)
{
    State& state = *g_state;
    ++state.updates;
    if (machine_handover::frame_start(updates())) {
        second_update::start_frame();
    }
}

template <std::size_t Index> void on_frame_start_work(safetyhook::Context& ctx)
{
    constexpr FrameStartWork work = frame_start_work[Index];
    if (machine_handover::frame_start(updates())) {
        if constexpr (work.frame_start != nullptr) {
            work.frame_start(ctx.eax);
        }
        return;
    }
    if constexpr (work.second_update != nullptr) {
        if (work.second_update() == second_update::GameWork::runs) {
            return;
        }
    }
    ctx.eip = game::address(work.after);
}

void on_limiter_wait(safetyhook::Context& ctx)
{
    ctx.eip = game::address(limiter_wait_skip);
}

void on_before_present(safetyhook::Context& ctx)
{
    const State& state = *g_state;
    if (state.grid.too_late_to_present(QpcWait::now())) {
        ctx.eip = game::address(present_skip);
        return;
    }
    state.wait.until(state.grid.display_time());
    if (!machine_handover::frame_start(updates()) && second_update::keeps_frame_on_screen()) {
        ctx.eip = game::address(present_skip);
    }
}

bool all_sites_match()
{
    return std::ranges::all_of(required_sites, [](const CodeSite& site) { return game::matches(site); })
        && std::ranges::all_of(frame_start_work, [](const FrameStartWork& work) { return game::matches(work.start); });
}

template <std::size_t... Index> void hook_frame_start_work(std::index_sequence<Index...>)
{
    ((g_frame_start_work_hooks[Index] = game::mid_hook_at(frame_start_work[Index].start, on_frame_start_work<Index>)),
        ...);
}

}

std::uint64_t updates()
{
    return g_state ? g_state->updates : 0;
}

bool install(HMODULE libafp)
{
    if (game::export_of<decltype(&hooked_afp_do_render)>(libafp, "afp_do_render") == nullptr || !all_sites_match()) {
        return false;
    }
    g_state.emplace();
    g_pass_start_hook = game::mid_hook_at(pass_start, on_pass_start);
    hook_frame_start_work(std::make_index_sequence<frame_start_work.size()>{});
    g_present_interval_hook = game::mid_hook_at(after_present_interval_set, on_present_interval_set);
    g_limiter_hook = game::mid_hook_at(limiter_wait, on_limiter_wait);
    g_before_present_hook = game::mid_hook_at(before_present, on_before_present);
    g_afp_render_hook = game::inline_hook_export(libafp, "afp_do_render", &hooked_afp_do_render);
    return g_afp_render_hook && g_pass_start_hook;
}

}
