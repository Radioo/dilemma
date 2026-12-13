#include "games/infinite_infection/frame_cues.h"

#include "games/infinite_infection/frame_loop.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <intrin.h>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <utility>

namespace dilemma::infinite_infection::frame_cues {

namespace {

constexpr int current_frame = 0x1010;
constexpr int success = 0;
constexpr std::int32_t no_frame = -1;
constexpr std::uint64_t updates_per_stock_frame = 2;
constexpr std::array<std::uintptr_t, 7> cue_returns{0x21CBE, 0x2C3B1, 0x38CAC, 0x3F9BC, 0x74778, 0x747E5, 0xDAA63};

struct Seen {
    std::uint64_t update = 0;
    std::uint64_t shown_since = 0;
    std::int32_t frame = no_frame;
    bool repeat = false;
};

std::map<std::pair<std::uintptr_t, int>, Seen> g_seen;
safetyhook::InlineHook g_get_param_hook;

bool repeat_of_last_update(std::uintptr_t cue, int clip, std::int32_t frame)
{
    const std::uint64_t update = frame_loop::updates();
    Seen& seen = g_seen[{cue, clip}];
    if (seen.update != update) {
        if (seen.update + 1 != update || seen.frame != frame) {
            seen.shown_since = update;
        }
        seen.repeat = (update - seen.shown_since) % updates_per_stock_frame != 0;
        seen.update = update;
        seen.frame = frame;
    }
    return seen.repeat;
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
    g_get_param_hook = game::inline_hook_export(libafp, "afp_mc_get_param", &hooked_get_param);
    return static_cast<bool>(g_get_param_hook);
}

}
