#include "games/vivid_wave/result_fade.h"

#include "core/memory.h"
#include "core/temporarily.h"
#include "core/units.h"
#include "games/vivid_wave/code_hooks.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <array>

namespace dilemma::vivid_wave::result_fade {

namespace {

constexpr CodeSite update_result{0x573170, {0x4C, 0x8B, 0xDC, 0x53, 0x48}};
constexpr CodeSite opacity_steps{0x5733B6, {0xF3, 0x0F, 0x58, 0x83, 0x30}};
constexpr CodeSite details_switch{0x573449, {0x48, 0x85, 0xC9, 0x74, 0x19}};
constexpr CodeSite fade_done{0x573612, {0x0F, 0x28, 0xBC, 0x24, 0x90}};
constexpr std::uintptr_t update_ends = 0x573923;
constexpr Field<std::int32_t> state{0x108};
constexpr Field<std::int32_t> frames_in_state{0x118};
constexpr Field<float> opacity{0xA30};
constexpr Field<decltype(safetyhook::Context::xmm7)> saved_xmm7{0x90};
constexpr std::int32_t showing = 1;

std::uintptr_t g_result = 0;
float g_step = 0;
bool g_replaying = false;

void on_opacity_steps(safetyhook::Context& ctx)
{
    if (g_replaying) {
        ctx.xmm0.f32[0] = g_step * units::half;
        return;
    }
    g_result = ctx.rbx;
    g_step = ctx.xmm0.f32[0];
}

void on_details_switch(safetyhook::Context& ctx)
{
    if (g_replaying) {
        ctx.rcx = 0;
    }
}

void on_fade_done(safetyhook::Context& ctx)
{
    if (g_replaying) {
        ctx.xmm7 = saved_xmm7.get(ctx.rsp);
        ctx.rip = game::address(update_ends);
    }
}

constexpr std::array hooks{
    CodeHook{opacity_steps, on_opacity_steps},
    CodeHook{details_switch, on_details_switch},
    CodeHook{fade_done, on_fade_done},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return game::matches(update_result) && install_all(hooks, g_hooks);
}

void start_frame()
{
    g_result = 0;
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    if (g_result >= block && g_result - block < size) {
        g_result = 0;
    }
}

void show_half_a_frame_ahead()
{
    if (g_result == 0) {
        return;
    }
    const Temporarily shown_state{state, g_result, showing};
    const Temporarily after_first_frame{frames_in_state, g_result, 1};
    const Temporarily shown_opacity{opacity, g_result, opacity.get(g_result)};
    g_replaying = true;
    game::Function<void (*)(std::uintptr_t)>{update_result.rva}.get()(g_result);
    g_replaying = false;
}

}
