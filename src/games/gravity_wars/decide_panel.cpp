#include "games/gravity_wars/decide_panel.h"

#include "core/memory.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <cstdint>

namespace dilemma::gravity_wars::decide_panel {

namespace {

constexpr CodeSite load_package{0x201A20, {0x81, 0xEC, 0x1C, 0x01, 0x00}};
constexpr std::uintptr_t panel_package = 35;
constexpr std::uintptr_t without_waiting = 1;
constexpr std::uintptr_t default_heap = 0x7FFFFFFF;

}

void load_ahead()
{
    static const bool known_build = game::matches(load_package);
    if (known_build) {
        register_calls::eax_of_recorded_call(
            game::address(load_package.rva), {.eax = panel_package, .second = without_waiting, .third = default_heap});
    }
}

}
