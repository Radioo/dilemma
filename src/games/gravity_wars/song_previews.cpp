#include "games/gravity_wars/song_previews.h"

#include "features/preview_player.h"
#include "features/song_previews.h"
#include "games/gravity_wars/decide_panel.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/sound_buffers.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::gravity_wars::song_previews {

namespace {

constexpr PerEdition<dilemma::song_previews::Layout> previews{
    .gravity_wars{
        .thread_create{0x26977C},
        .files{.open{0x269860}, .fstat{0x269844}, .read{0x269858}, .close{0x269854}},
        .load_file{0x1B0420, {0x55, 0x8B, 0xEC, 0x83, 0xE4}},
        .file_buffer = 0x31E078,
        .stop_slot = 0x1F0960,
        .fill_slot = 0x1F03F0,
        .preview_slot = 4,
        .decode_call{0x1F3726, {0xE8, 0xE5, 0xF2, 0xFF, 0xFF}},
        .decode = 0x1F2A10,
        .slot{.samples_to_fill = sound_buffers::samples_to_fill, .samples_size{0x1864}, .format = 0x1870},
    },
    .heavenly_haven{
        .thread_create{0x2D289C},
        .files{.open{0x2D2880}, .fstat{0x2D2858}, .read{0x2D2878}, .close{0x2D2874}},
        .load_file{0x1F36F0, {0x55, 0x8B, 0xEC, 0x83, 0xE4}},
        .file_buffer = 0x3B0130,
        .stop_slot = 0x250440,
        .fill_slot = 0x24FE60,
        .preview_slot = 5,
        .decode_call{0x253286, {0xE8, 0x65, 0xF2, 0xFF, 0xFF}},
        .decode = 0x2524F0,
        .slot{.samples_to_fill = sound_buffers::samples_to_fill, .samples_size{0x197C}, .format = 0x1988},
    },
};

constexpr PerEdition<preview_player::Layout> player{
    .gravity_wars{
        .asked{0x43074, {0x89, 0x5E, 0x08, 0x89, 0x6E}},
        .due{0x43193, {0x83, 0x7B, 0x08, 0xFF, 0x0F}},
        .nothing_due = 0x43387,
    },
    .heavenly_haven{
        .asked{0x4806A, {0x89, 0x5F, 0x08, 0x89, 0x47}},
        .due{0x48183, {0x83, 0x7B, 0x08, 0xFF, 0x0F}},
        .nothing_due = 0x48378,
        .also_when_asked = decide_panel::load_ahead,
    },
};

}

bool install()
{
    return sound_buffers::install() && preview_player::install(*player, *previews);
}

}
