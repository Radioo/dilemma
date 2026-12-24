#include "games/infinite_infection/headphones.h"

#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::infinite_infection::headphones {

namespace {

using LevelFn = std::uint8_t(__cdecl*)();
using SaveLevelFn = int(__fastcall*)(std::uintptr_t profile, int level);

constexpr CodeSite get_level{0x94E90, {0xE8, 0xCB, 0xC2, 0x04, 0x00}};
constexpr CodeSite save_level{0xC5A20, {0xE8, 0xCB, 0xF4, 0xFC, 0xFF}};
constexpr game::Global<std::uintptr_t> io_device{0x3398D78};
constexpr game::Global<std::uint8_t> jack_plugged{0x1891C2};
constexpr std::uintptr_t profile = 0x5D79830;

}

bool matches_build()
{
    return game::matches(get_level) && game::matches(save_level);
}

bool plugged_in()
{
    return io_device.get() != 0 && jack_plugged.get() != 0;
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
}

}
