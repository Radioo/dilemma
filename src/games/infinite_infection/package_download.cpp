#include "games/infinite_infection/package_download.h"

#include "core/memory.h"
#include "features/machine_handover.h"
#include "games/infinite_infection/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <cstdint>

namespace dilemma::infinite_infection::package_download {

namespace {

constexpr CodeSite download_step{0x5549A, {0xE8, 0x41, 0x0D, 0x07, 0x00}};
constexpr std::uintptr_t after_download_states = 0x554E4;
constexpr CodeSite before_dots_count_step{0x5568C, {0x8B, 0x86, 0x8C, 0x00, 0x00}};
constexpr Field<std::uintptr_t> download_work{0x8C};
constexpr Field<std::int32_t> dots_count{0x10};

safetyhook::MidHook g_download_step_hook;
safetyhook::MidHook g_dots_count_hook;

void on_download_step(safetyhook::Context& context)
{
    if (!machine_handover::frame_start(frame_loop::updates())) {
        context.eip = game::address(after_download_states);
    }
}

void on_dots_count_step(safetyhook::Context& context)
{
    if (machine_handover::frame_start(frame_loop::updates())) {
        return;
    }
    const std::uintptr_t work = download_work.get(context.esi);
    dots_count.set(work, dots_count.get(work) - 1);
}

}

bool install()
{
    if (!game::matches(download_step) || !game::matches(before_dots_count_step)) {
        return false;
    }
    g_download_step_hook = game::mid_hook_at(download_step, on_download_step);
    g_dots_count_hook = game::mid_hook_at(before_dots_count_step, on_dots_count_step);
    return g_download_step_hook && g_dots_count_hook;
}

}
