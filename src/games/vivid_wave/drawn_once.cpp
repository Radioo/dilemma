#include "games/vivid_wave/drawn_once.h"

#include "core/memory.h"
#include "core/used_draws.h"
#include "games/vivid_wave/code_hooks.h"

#include <safetyhook.hpp>

#include <array>

namespace dilemma::vivid_wave::drawn_once {

namespace {

constexpr CodeSite quad_drawn{0x249DA7, {0x0F, 0xBA, 0xF0, 0x1E, 0x89}};
constexpr CodeSite shader_quad_drawn{0x51BF3A, {0x0F, 0xBA, 0xF0, 0x1E, 0x89}};
constexpr CodeSite batch_drawn{0x5277F0, {0xC7, 0x85, 0x80, 0x00, 0x00}};
constexpr CodeSite long_notes_drawn{0x527F54, {0x48, 0x8B, 0xCE, 0xE8, 0x24}};
constexpr CodeSite short_notes_drawn{0x53711C, {0xC7, 0x86, 0x08, 0x02, 0x00}};
constexpr std::uint32_t quad_shown = 0x40000000;
constexpr Field<std::uint32_t> batch_count{0x80};
constexpr Field<std::uint32_t> long_notes_count{0xB8};
constexpr Field<std::uint32_t> short_notes_count{0x208};

bool g_recording = false;
UsedDraws g_quads;
UsedDraws g_lane;

void lane_drawn(const Field<std::uint32_t>& count, std::uintptr_t batch)
{
    if (g_recording) {
        g_lane.drawn({.address = count.at(batch), .queued = count.get(batch)});
    }
}

void on_quad_drawn(safetyhook::Context& ctx)
{
    const auto flags = static_cast<std::uint32_t>(ctx.rax);
    if (g_recording && (flags & quad_shown) != 0) {
        g_quads.drawn({.address = ctx.rbx, .queued = flags, .used = flags & ~quad_shown});
    }
}

void on_batch_drawn(safetyhook::Context& ctx)
{
    lane_drawn(batch_count, ctx.rbp);
}

void on_long_notes_drawn(safetyhook::Context& ctx)
{
    lane_drawn(long_notes_count, ctx.rsi);
}

void on_short_notes_drawn(safetyhook::Context& ctx)
{
    lane_drawn(short_notes_count, ctx.rsi);
}

constexpr std::array hooks{
    CodeHook{quad_drawn, on_quad_drawn},
    CodeHook{shader_quad_drawn, on_quad_drawn},
    CodeHook{batch_drawn, on_batch_drawn},
    CodeHook{long_notes_drawn, on_long_notes_drawn},
    CodeHook{short_notes_drawn, on_short_notes_drawn},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

void start_frame()
{
    g_quads.start_frame();
    g_lane.start_frame();
    g_recording = true;
}

void give_lane_back()
{
    g_lane.give_back();
}

void give_quads_back()
{
    g_recording = false;
    g_quads.give_back();
}

void show_frame_again()
{
    g_quads.take_back();
    g_lane.take_back();
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    g_quads.forget_freed(block, size);
    g_lane.forget_freed(block, size);
}

}
