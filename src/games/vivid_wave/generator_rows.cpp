#include "games/vivid_wave/generator_rows.h"

#include "core/approach.h"
#include "core/memory.h"
#include "core/temporarily.h"
#include "games/vivid_wave/code_hooks.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <array>

namespace dilemma::vivid_wave::generator_rows {

namespace {

constexpr CodeSite move_rows{0x503980, {0x40, 0x55, 0x56, 0x57, 0x41}};
constexpr CodeSite distance_known{0x503B05, {0x45, 0x85, 0xF6, 0x75, 0x04}};
constexpr Field<std::uint8_t> rows_move{0x6C};
constexpr Approach rows_approach{.kept_per_frame = 0.7};
constexpr std::int32_t moved_in_one_frame = 5;

bool g_replaying = false;
std::uintptr_t g_list = 0;

void on_move_rows(safetyhook::Context& ctx)
{
    if (!g_replaying) {
        g_list = ctx.rcx;
    }
}

void on_distance_known(safetyhook::Context& ctx)
{
    if (g_replaying && static_cast<std::int32_t>(ctx.rax) < moved_in_one_frame) {
        ctx.r14 = static_cast<std::uint32_t>(static_cast<std::int32_t>(ctx.r14) / 2);
    }
}

constexpr std::array hooks{
    CodeHook{move_rows, on_move_rows},
    CodeHook{distance_known, on_distance_known},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

void start_frame()
{
    g_list = 0;
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    if (g_list - block < size) {
        g_list = 0;
    }
}

void show_half_a_frame_ahead()
{
    if (g_list == 0) {
        return;
    }
    const auto share = static_cast<float>(1.0 - gap_half_a_frame_after(rows_approach, 1.0));
    const Temporarily still_moves{rows_move, g_list, rows_move.get(g_list)};
    g_replaying = true;
    game::Function<void (*)(std::uintptr_t, float)>{move_rows.rva}.get()(g_list, share);
    g_replaying = false;
}

}
