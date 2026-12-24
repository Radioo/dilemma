#include "games/vivid_wave/song_play.h"

#include "games/vivid_wave/code_hooks.h"

#include <safetyhook.hpp>

#include <array>

namespace dilemma::vivid_wave::song_play {

namespace {

constexpr CodeSite updated{0x52EAE4, {0x48, 0x8B, 0x41, 0x08, 0x33}};
constexpr CodeSite deleted{0x138440, {0x48, 0x89, 0x5C, 0x24, 0x08}};

std::uintptr_t g_play = 0;

void on_updated(safetyhook::Context& ctx)
{
    g_play = ctx.rcx;
}

void on_deleted(safetyhook::Context& ctx)
{
    if (ctx.rcx == g_play) {
        g_play = 0;
    }
}

constexpr std::array hooks{CodeHook{updated, on_updated}, CodeHook{deleted, on_deleted}};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

std::uintptr_t current()
{
    return g_play;
}

}
