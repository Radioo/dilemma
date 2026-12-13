#include "games/infinite_infection/hi_speed_limit.h"

#include "features/hi_speed_limit.h"
#include "hook/game_module.h"

#include <array>
#include <cstdint>

namespace dilemma::infinite_infection::hi_speed_limit {

namespace {

namespace limit = dilemma::hi_speed_limit;

constexpr std::uint16_t stock_limit = 96;
constexpr std::uint16_t stock_pad_limit = stock_limit * limit::pad_units_per_sixteenth;
constexpr std::uint8_t mov_eax = 0xB8;
constexpr std::uint8_t mov_esi = 0xBE;

constexpr game::CodePatch mov_limit(std::uintptr_t rva, std::uint8_t opcode)
{
    return {{rva, {opcode, limit::low(stock_limit), limit::high(stock_limit), 0x00, 0x00}},
        {opcode, limit::low(limit::limit), limit::high(limit::limit), 0x00, 0x00}};
}

constexpr game::CodePatch mov_pad_limit(std::uintptr_t rva)
{
    return {{rva, {mov_eax, limit::low(stock_pad_limit), limit::high(stock_pad_limit), 0x00, 0x00}},
        {mov_eax, limit::low(limit::pad_limit), limit::high(limit::pad_limit), 0x00, 0x00}};
}

constexpr std::array limit_stores{
    mov_limit(0x8CBFA, mov_eax),
    mov_limit(0x8D0D6, mov_esi),
    mov_pad_limit(0x8D0E6),
    mov_pad_limit(0x8D11B),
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
