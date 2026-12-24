#include "games/gravity_wars/package_waits.h"

#include "games/gravity_wars/edition.h"
#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <cstdint>

namespace dilemma::gravity_wars::package_waits {

namespace {

constexpr std::array<std::uint8_t, 2> push_one_millisecond{0x6A, 0x01};

constexpr std::array<CodeSite, 3> ten_millisecond_waits{{
    {0x200BE7, {0x6A, 0x0A, 0xFF, 0xD6, 0x83}},
    {0x200DB2, {0x6A, 0x0A, 0xFF, 0x15, 0x68}},
    {0x201DA2, {0x6A, 0x0A, 0xFF, 0xD7, 0x83}},
}};

}

bool install()
{
    if (running_edition() != Edition::heavenly_haven) {
        return true;
    }
    return std::ranges::all_of(ten_millisecond_waits, [](const CodeSite& site) { return game::matches(site); })
        && std::ranges::all_of(
            ten_millisecond_waits, [](const CodeSite& site) { return game::patch_code(site, push_one_millisecond); });
}

}
