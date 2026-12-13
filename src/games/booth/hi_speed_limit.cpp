#include "games/booth/hi_speed_limit.h"

#include "features/hi_speed_limit.h"
#include "hook/game_module.h"

#include <array>
#include <cstdint>

namespace dilemma::booth::hi_speed_limit {

namespace {

namespace limit = dilemma::hi_speed_limit;

constexpr std::uint16_t stock_limit = 80;
constexpr std::uint16_t stock_pad_limit = stock_limit * limit::pad_units_per_sixteenth;

constexpr std::array limit_stores{
    game::CodePatch{{0x56D3E, {0xC7, 0x42, 0x18, limit::low(stock_limit), 0x00}},
        {0xC7, 0x42, 0x18, limit::low(limit::limit), 0x00}},
    game::CodePatch{{0x571B8, {0xC7, 0x42, 0x18, limit::low(stock_limit), 0x00}},
        {0xC7, 0x42, 0x18, limit::low(limit::limit), 0x00}},
    game::CodePatch{{0x571C2, {0xB8, limit::low(stock_pad_limit), limit::high(stock_pad_limit), 0x00, 0x00}},
        {0xB8, limit::low(limit::pad_limit), limit::high(limit::pad_limit), 0x00, 0x00}},
};

}

bool install()
{
    for (const game::CodePatch& patch : limit_stores) {
        if (!game::matches(patch.site)) {
            return false;
        }
    }
    game::patch_all(limit_stores);
    return true;
}

}
