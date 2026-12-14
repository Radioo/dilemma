#include "games/infinite_infection/frame_cues.h"

#include "core/cue_repeats.h"
#include "core/memory.h"
#include "games/infinite_infection/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <intrin.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>

namespace dilemma::infinite_infection::frame_cues {

namespace {

constexpr int current_frame = 0x1010;
constexpr int success = 0;
constexpr std::int32_t no_frame = -1;
constexpr std::array<std::uintptr_t, 8> cue_returns{
    0x21CBE, 0x2C3B1, 0x38CAC, 0x3F9BC, 0x74778, 0x747E5, 0xA6776, 0xDAA63};
constexpr CodeSite music_select_frame_compare{0xA4F7E, {0x83, 0xF8, 0x5A, 0x75, 0x10}};
constexpr std::uintptr_t movie_clip_id = 0x108;

CueRepeats g_repeats;
safetyhook::InlineHook g_get_param_hook;
safetyhook::MidHook g_music_select_frame_hook;

bool repeat_of_last_update(std::uintptr_t cue, int clip, std::int32_t frame)
{
    return g_repeats.repeated(cue, clip, frame, frame_loop::updates());
}

void on_music_select_frame_compare(safetyhook::Context& ctx)
{
    const int clip = read<int>(ctx.ebx + movie_clip_id);
    if (repeat_of_last_update(music_select_frame_compare.rva, clip, static_cast<std::int32_t>(ctx.eax))) {
        ctx.eax = static_cast<std::uintptr_t>(no_frame);
    }
}

int __cdecl hooked_get_param(
    int clip, int param, void* out, void* second, void* third, void* fourth, void* fifth, void* sixth)
{
    const int result = g_get_param_hook.ccall<int>(clip, param, out, second, third, fourth, fifth, sixth);
    if (param != current_frame || result != success || out == nullptr) {
        return result;
    }
    const std::uintptr_t cue = address_of(_ReturnAddress()) - game::base();
    if (!std::ranges::contains(cue_returns, cue)) {
        return result;
    }
    std::int32_t frame = 0;
    std::memcpy(&frame, out, sizeof(frame));
    if (repeat_of_last_update(cue, clip, frame)) {
        std::memcpy(out, &no_frame, sizeof(no_frame));
    }
    return result;
}

}

bool install(HMODULE libafp)
{
    if (!game::matches(music_select_frame_compare)) {
        return false;
    }
    g_get_param_hook = game::inline_hook_export(libafp, "afp_mc_get_param", &hooked_get_param);
    g_music_select_frame_hook = game::mid_hook_at(music_select_frame_compare, on_music_select_frame_compare);
    return static_cast<bool>(g_get_param_hook) && static_cast<bool>(g_music_select_frame_hook);
}

}
