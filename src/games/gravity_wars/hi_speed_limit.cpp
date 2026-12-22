#include "games/gravity_wars/hi_speed_limit.h"

#include "games/gravity_wars/edition.h"
#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <span>

namespace dilemma::gravity_wars::hi_speed_limit {

namespace {

constexpr double limit = 9.9;
constexpr double fastest_bpm = 999.0;
constexpr double scroll_speed_limit = fastest_bpm * limit;

constexpr std::array limit_reads_in_gravity_wars{
    game::ConstantOperand{{0x1198AC, {0x05, 0xF8, 0x05, 0x28, 0x10}}, &limit},
    game::ConstantOperand{{0x11993F, {0x05, 0xF8, 0x05, 0x28, 0x10}}, &limit},
    game::ConstantOperand{{0x119FC6, {0x05, 0xF8, 0x05, 0x28, 0x10}}, &limit},
    game::ConstantOperand{{0x11984C, {0x1D, 0xE0, 0x4E, 0x2C, 0x10}}, &scroll_speed_limit},
};
constexpr std::array limit_reads_in_heavenly_haven{
    game::ConstantOperand{{0x127F52, {0x05, 0xA8, 0x94, 0x2E, 0x10}}, &limit},
    game::ConstantOperand{{0x12871C, {0x05, 0xA8, 0x94, 0x2E, 0x10}}, &limit},
    game::ConstantOperand{{0x127F24, {0x1D, 0xF0, 0xE0, 0x33, 0x10}}, &scroll_speed_limit},
};

}

bool install()
{
    const std::span<const game::ConstantOperand> limit_reads = running_edition() == Edition::heavenly_haven
        ? std::span<const game::ConstantOperand>{limit_reads_in_heavenly_haven}
        : std::span<const game::ConstantOperand>{limit_reads_in_gravity_wars};
    const auto matches = [](const game::ConstantOperand& operand) { return game::matches(operand.site); };
    return std::ranges::all_of(limit_reads, matches) && std::ranges::all_of(limit_reads, game::patch_constant_operand);
}

}
