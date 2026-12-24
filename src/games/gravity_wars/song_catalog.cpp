#include "games/gravity_wars/song_catalog.h"

#include "games/gravity_wars/edition.h"
#include "sub_screen/song_records.h"

namespace dilemma::gravity_wars::song_catalog {

namespace {

constexpr PerEdition<const char*> no_jacket{
    .gravity_wars = "gravity_station/jk_dummy", .heavenly_haven = "jacket/jk_004_dummy"};

}

dilemma::sub_screen::Songs read(const std::filesystem::path& file, const dilemma::sub_screen::AssetLibrary& assets)
{
    return dilemma::sub_screen::read_song_records({.file = file,
                                                      .jacket_prefix = "jacket/",
                                                      .no_jacket = *no_jacket,
                                                      .large_jacket = dilemma::sub_screen::large_jacket_with_version},
        assets);
}

}
