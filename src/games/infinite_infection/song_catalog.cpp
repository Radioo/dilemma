#include "games/infinite_infection/song_catalog.h"

#include "sub_screen/song_records.h"

namespace dilemma::infinite_infection::song_catalog {

dilemma::sub_screen::Songs read(const std::filesystem::path& file, const dilemma::sub_screen::AssetLibrary& assets)
{
    return dilemma::sub_screen::read_song_records({.file = file,
                                                      .jacket_prefix = "infection_jacket/",
                                                      .no_jacket = "infection_jacket/jk_dummy",
                                                      .large_jacket = dilemma::sub_screen::large_jacket_with_version},
        assets);
}

}
