#include "games/vivid_wave/hi_speed_limit.h"

#include "hook/game_module.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>

namespace dilemma::vivid_wave::hi_speed_limit {

namespace {

constexpr double game_limit = 8.0;
constexpr double limit = 9.9;
constexpr double fastest_bpm = 999.0;

struct RaisedConstant {
    game::Global<double> constant;
    double from;
    double to;
};

constexpr std::array raised_constants{
    RaisedConstant{.constant{0x750E90}, .from = game_limit, .to = limit},
    RaisedConstant{.constant{0x751020}, .from = fastest_bpm * game_limit, .to = fastest_bpm * limit},
};

constexpr game::CodePatch song_effect_length{
    .site{0x53F60C, {0x05, 0x7F, 0x18, 0x21, 0x00}},
    .replacement{0x05, 0x3F, 0x20, 0x19, 0x00},
};

bool raise(const RaisedConstant& raised)
{
    const auto before = std::bit_cast<std::array<std::uint8_t, sizeof(double)>>(raised.from);
    const auto after = std::bit_cast<std::array<std::uint8_t, sizeof(double)>>(raised.to);
    CodeSite site{.rva = raised.constant.rva, .bytes{}};
    std::copy_n(before.begin(), site.bytes.size(), site.bytes.begin());
    return game::patch_code(site, after);
}

}

bool install()
{
    const auto matches = [](const RaisedConstant& raised) { return raised.constant.get() == raised.from; };
    return std::ranges::all_of(raised_constants, matches)
        && game::patch_code(song_effect_length.site, song_effect_length.replacement)
        && std::ranges::all_of(raised_constants, raise);
}

}
