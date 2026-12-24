#include "games/infinite_infection/known_files.h"

#include "features/known_files.h"

namespace dilemma::infinite_infection::known_files {

namespace {

constexpr dilemma::known_files::Layout song_files{
    .thread_create{0x12F768},
    .existence_looked_up{0xDD548, {0xFF, 0x15, 0x78, 0xF6, 0x12}},
    .lstat_import = 0x12F678,
};

}

bool install()
{
    return dilemma::known_files::install(song_files);
}

}
