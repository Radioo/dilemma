#include "games/vivid_wave/song_catalog.h"

#include "sub_screen/song_records.h"

#include <cstddef>
#include <format>
#include <string>

namespace dilemma::vivid_wave::song_catalog {

namespace {

constexpr const char* no_jacket = "vivid_matching/lo_jak_eff";

std::string jacket_name(const dilemma::sub_screen::SongKey& song, std::size_t chart)
{
    return std::format("jk_{:04}_{}_t", song.id, chart);
}

std::string large_jacket(const dilemma::sub_screen::SongKey& song, std::size_t chart)
{
    return std::format("music/{0:04}_{1}/jk_{0:04}_{2}.png", song.id, song.name, chart);
}

}

dilemma::sub_screen::Songs read(const std::filesystem::path& file, const dilemma::sub_screen::AssetLibrary& assets)
{
    return dilemma::sub_screen::read_song_records({.file = file,
                                                      .jacket_prefix = "jacket/",
                                                      .jacket_name = jacket_name,
                                                      .no_jacket = no_jacket,
                                                      .large_jacket = large_jacket},
        assets);
}

}
