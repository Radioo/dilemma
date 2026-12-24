#include "games/gravity_wars/known_files.h"

#include "features/known_files.h"
#include "games/gravity_wars/edition.h"

namespace dilemma::gravity_wars::known_files {

namespace {

constexpr PerEdition<dilemma::known_files::Layout> song_files{
    .gravity_wars{
        .thread_create{0x26977C},
        .existence_looked_up{0x1C27A8, {0xFF, 0x15, 0xAC, 0x97, 0x26}},
        .lstat_import = 0x2697AC,
    },
    .heavenly_haven{
        .thread_create{0x2D289C},
        .existence_looked_up{0x208021, {0xFF, 0x15, 0xC8, 0x27, 0x2D}},
        .lstat_import = 0x2D27C8,
    },
};

}

bool install()
{
    return dilemma::known_files::install(*song_files);
}

}
