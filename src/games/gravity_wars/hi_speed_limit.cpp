#include "games/gravity_wars/hi_speed_limit.h"

#include "hook/game_module.h"

#include <array>

namespace dilemma::gravity_wars::hi_speed_limit {

namespace {

constexpr double limit = 9.9;
constexpr double fastest_bpm = 999.0;
constexpr double scroll_speed_limit = fastest_bpm * limit;

constexpr std::array limit_reads{
    game::ConstantOperand{{0x1198AC, {0x05, 0xF8, 0x05, 0x28, 0x10}}, &limit},
    game::ConstantOperand{{0x11993F, {0x05, 0xF8, 0x05, 0x28, 0x10}}, &limit},
    game::ConstantOperand{{0x119FC6, {0x05, 0xF8, 0x05, 0x28, 0x10}}, &limit},
    game::ConstantOperand{{0x11984C, {0x1D, 0xE0, 0x4E, 0x2C, 0x10}}, &scroll_speed_limit},
};

}

bool install()
{
    for (const game::ConstantOperand& operand : limit_reads) {
        if (!game::matches(operand.site)) {
            return false;
        }
    }
    game::patch_all(limit_reads);
    return true;
}

}
