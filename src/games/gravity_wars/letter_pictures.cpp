#include "games/gravity_wars/letter_pictures.h"

#include "features/letter_pictures.h"
#include "games/gravity_wars/edition.h"

#include <windows.h>

#include <array>

namespace dilemma::gravity_wars::letter_pictures {

namespace {

constexpr const char* rounded_gothic
    = "\x82\x63\x82\x65\x82\x6f\x91\xbe\x8a\xdb\x83\x53\x83\x56\x83\x62\x83\x4e\x91\xcc";
constexpr std::array music_select_heights{10L, 12L, 16L, 18L};

constexpr PerEdition<dilemma::letter_pictures::Layout> menu_letters{
    .gravity_wars{
        .thread_create{0x26977C},
        .letter_drawn{0x1A3390, {0x83, 0xEC, 0x28, 0x53, 0x55}},
        .get_glyph_outline_import = 0x269028,
        .menu_font = rounded_gothic,
        .heights = music_select_heights,
    },
    .heavenly_haven{
        .thread_create{0x2D289C},
        .letter_drawn{0x1E5430, {0x83, 0xEC, 0x28, 0x53, 0x55}},
        .get_glyph_outline_import = 0x2D2028,
        .menu_font = rounded_gothic,
        .heights = music_select_heights,
    },
};

}

bool install()
{
    return dilemma::letter_pictures::install(*menu_letters);
}

}
