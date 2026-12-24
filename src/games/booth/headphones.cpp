#include "games/booth/headphones.h"

#include "core/memory.h"
#include "hook/game_module.h"

#include <cstdint>
#include <utility>

namespace dilemma::booth::headphones {

namespace {

using LevelFn = std::uint8_t(__cdecl*)();
using SaveLevelFn = int(__fastcall*)(std::uintptr_t profile, int level);

constexpr CodeSite get_level{0x5BCC0, {0xE8, 0x5B, 0x88, 0x02, 0x00}};
constexpr CodeSite save_level{0x73260, {0xE8, 0xEB, 0x8A, 0xFE, 0xFF}};
constexpr CodeSite music_select_headphones{0x4AE50, {0x51, 0x8B, 0x86, 0xB8, 0x05}};
constexpr CodeSite result_headphones{0x61FA0, {0x53, 0x55, 0x57, 0xBF, 0x1B}};
constexpr Field<std::uint8_t> music_select_level_shown{0x5D6};
constexpr Field<std::uint8_t> result_level_shown{0x373};
constexpr game::Global<std::uintptr_t> io_device{0x3312070};
constexpr Field<std::int32_t> jack_plugged{0x44};
constexpr std::uintptr_t profile = 0x5498710;

safetyhook::MidHook g_music_select_hook;
safetyhook::MidHook g_result_hook;
bool g_changed = false;

void on_music_select_headphones(safetyhook::Context& ctx)
{
    if (std::exchange(g_changed, false)) {
        music_select_level_shown.set(ctx.esi, 0);
    }
}

void on_result_headphones(safetyhook::Context& ctx)
{
    if (std::exchange(g_changed, false)) {
        result_level_shown.set(ctx.esi, 0);
    }
}

}

bool install()
{
    if (!game::matches(get_level) || !game::matches(save_level)) {
        return false;
    }
    g_music_select_hook = game::mid_hook_at(music_select_headphones, on_music_select_headphones);
    g_result_hook = game::mid_hook_at(result_headphones, on_result_headphones);
    return g_music_select_hook && g_result_hook;
}

bool plugged_in()
{
    const std::uintptr_t device = io_device.get();
    return device != 0 && jack_plugged.get(device) != 0;
}

int level()
{
    if (io_device.get() == 0) {
        return 0;
    }
    return function_at<LevelFn>(get_level.address(game::base()))();
}

void set_level(int level)
{
    function_at<SaveLevelFn>(save_level.address(game::base()))(game::address(profile), level);
    g_changed = true;
}

}
