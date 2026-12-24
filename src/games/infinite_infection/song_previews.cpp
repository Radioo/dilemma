#include "games/infinite_infection/song_previews.h"

#include "features/preview_player.h"
#include "features/song_previews.h"

#include <cstddef>
#include <cstdint>

namespace dilemma::infinite_infection::song_previews {

namespace {

constexpr std::uintptr_t samples_in_slot = 0x901634;

constexpr dilemma::song_previews::Layout previews{
    .thread_create{0x12F768},
    .files{.open{0x12F738}, .fstat{0x12F718}, .read{0x12F730}, .close{0x12F72C}},
    .load_file{0xD3A60, {0x55, 0x8B, 0xEC, 0x83, 0xE4}},
    .file_buffer = 0x190E00,
    .stop_slot = 0xF6610,
    .fill_slot = 0xF6580,
    .preview_slot = 4,
    .decode_call{0xF8702, {0xE8, 0x39, 0xFA, 0xFF, 0xFF}},
    .decode = 0xF8140,
    .slot{
        .samples_to_fill = [](std::uintptr_t slot, std::size_t) { return slot + samples_in_slot; },
        .samples_size{0x2101634},
        .format = 0x2101640,
    },
};

constexpr preview_player::Layout player{
    .asked{0x21104, {0x89, 0x5E, 0x08, 0x89, 0x6E}},
    .due{0x21203, {0x83, 0x7B, 0x08, 0xFF, 0x0F}},
    .nothing_due = 0x213F5,
};

}

bool install()
{
    return preview_player::install(player, previews);
}

}
