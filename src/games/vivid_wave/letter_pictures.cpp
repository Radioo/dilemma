#include "games/vivid_wave/letter_pictures.h"

#include "features/letter_pictures.h"
#include "games/vivid_wave/avs.h"

#include <windows.h>

#include <array>

namespace dilemma::vivid_wave::letter_pictures {

namespace {

constexpr std::array music_select_heights{14L, 15L, 16L, 20L, 22L, 24L, 30L, 36L};

constexpr dilemma::letter_pictures::Layout menu_letters{
    .thread_create = avs::thread_create,
    .letter_drawn{0x60C396, {0xFF, 0x15, 0x24, 0xED, 0x06}},
    .get_glyph_outline_import = 0x67B0C0,
    .menu_font = "DFPMaruGothic-SB",
    .heights = music_select_heights,
};

}

bool install()
{
    return dilemma::letter_pictures::install(menu_letters);
}

}
