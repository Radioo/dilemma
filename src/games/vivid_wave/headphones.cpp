#include "games/vivid_wave/headphones.h"

#include "games/vivid_wave/player_settings.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::vivid_wave::headphones {

namespace {

using LevelFn = int (*)();
using SaveLevelFn = std::uintptr_t (*)(std::uintptr_t settings, std::uint8_t level);

constexpr game::Function<bool (*)(int input)> input_held{0x40D6E0};
constexpr CodeSite get_level{0x40D770, {0x48, 0x83, 0xEC, 0x28, 0xE8}};
constexpr CodeSite save_level{0x4D10F0, {0x48, 0x83, 0xEC, 0x28, 0xE8}};
constexpr int headphones_plugged = 10;
constexpr int recorder_plugged = 11;

}

bool matches_build()
{
    return game::matches(get_level) && game::matches(save_level);
}

bool plugged_in()
{
    return input_held.get()(headphones_plugged) && !input_held.get()(recorder_plugged);
}

int level()
{
    return function_at<LevelFn>(game::address(get_level.rva))();
}

void set_level(int level)
{
    if (const std::uintptr_t settings = player_settings::address(); settings != 0) {
        function_at<SaveLevelFn>(game::address(save_level.rva))(settings, static_cast<std::uint8_t>(level));
    }
}

}
