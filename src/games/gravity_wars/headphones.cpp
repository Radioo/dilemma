#include "games/gravity_wars/headphones.h"

#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/player_params.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::gravity_wars::headphones {

namespace {

using LevelFn = std::uint8_t(__cdecl*)();
using SaveLevelFn = int(__fastcall*)(std::uintptr_t profile, int level);

constexpr PerEdition<CodeSite> get_level{
    .gravity_wars{0x124480, {0xE8, 0x1B, 0x54, 0x0A, 0x00}},
    .heavenly_haven{0x1376D0, {0xE8, 0x2B, 0x81, 0x0D, 0x00}},
};
constexpr PerEdition<CodeSite> save_level{
    .gravity_wars{0x19B740, {0xE8, 0xDB, 0x8D, 0xF8, 0xFF}},
    .heavenly_haven{0x1C8790, {0xE8, 0xDB, 0xEF, 0xF6, 0xFF}},
};
constexpr PerEdition<game::Global<std::uintptr_t>> io_device{.gravity_wars{0x3529584}, .heavenly_haven{0x35BD6BC}};
constexpr PerEdition<game::Global<std::uint8_t>> jack_plugged{.gravity_wars{0x317426}, .heavenly_haven{0x3A1CCA}};
constexpr std::uintptr_t profile_in_gravity_wars = 0x81508E8;

std::uintptr_t profile()
{
    return running_edition() == Edition::heavenly_haven ? player_params::settings_in_heavenly_haven()
                                                        : game::address(profile_in_gravity_wars);
}

}

bool matches_build()
{
    return game::matches(*get_level) && game::matches(*save_level);
}

bool plugged_in()
{
    return io_device->get() != 0 && jack_plugged->get() != 0;
}

int level()
{
    if (io_device->get() == 0) {
        return 0;
    }
    return function_at<LevelFn>(get_level->address(game::base()))();
}

void set_level(int level)
{
    if (const std::uintptr_t player = profile(); player != 0) {
        function_at<SaveLevelFn>(save_level->address(game::base()))(player, level);
    }
}

}
