#include "games/infinite_infection/letter_pictures.h"

#include "features/letter_pictures.h"

#include <windows.h>

#include <array>

namespace dilemma::infinite_infection::letter_pictures {

namespace {

constexpr const char* rounded_gothic
    = "\x82\x63\x82\x65\x82\x6f\x91\xbe\x8a\xdb\x83\x53\x83\x56\x83\x62\x83\x4e\x91\xcc";
constexpr std::array music_select_heights{16L};

constexpr dilemma::letter_pictures::Layout menu_letters{
    .thread_create{0x12F768},
    .letter_drawn{0xCA400, {0x83, 0xEC, 0x28, 0x53, 0x55}},
    .get_glyph_outline_import = 0x12F024,
    .menu_font = rounded_gothic,
    .heights = music_select_heights,
};

}

bool install()
{
    return dilemma::letter_pictures::install(menu_letters);
}

}
