#include "games/booth/song_catalog.h"

#include "sub_screen/music_database.h"
#include "sub_screen/song_search.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <map>
#include <string_view>
#include <utility>

namespace dilemma::booth::song_catalog {

namespace {

using dilemma::sub_screen::AssetLibrary;
using dilemma::sub_screen::Chart;
using dilemma::sub_screen::load_music_database;
using dilemma::sub_screen::Song;
using dilemma::sub_screen::Songs;
using dilemma::sub_screen::wide_from_shift_jis;

constexpr std::array chart_names{"novice", "advanced", "exhaust"};

struct Names {
    std::wstring title;
    std::wstring artist;
};

using NamesById = std::map<std::size_t, Names>;

NamesById read_names(const std::filesystem::path& file)
{
    const pugi::xml_document document = load_music_database(file);
    NamesById names;
    for (const pugi::xml_node& music : document.document_element().children("music")) {
        const pugi::xml_node info = music.child("info");
        names.emplace(music.attribute("id").as_uint(),
            Names{.title = wide_from_shift_jis(info.child_value("title_name")),
                .artist = wide_from_shift_jis(info.child_value("artist_name"))});
    }
    return names;
}

std::string_view info_of(const pugi::xml_node& music, const char* name)
{
    return music.find_child_by_attribute("info", "attr", name).child_value();
}

std::wstring plain_title(const pugi::xml_node& music)
{
    std::wstring title = wide_from_shift_jis(info_of(music, "ascii"));
    std::ranges::replace(title, L'_', L' ');
    return title;
}

std::string jacket_of(const AssetLibrary& assets, std::size_t id, std::size_t chart)
{
    const std::string own = std::format("booth_jacket/jk_001_{:04}_{}", id, chart + 1);
    return assets.image(own).empty() ? std::format("booth_jacket/jk_001_{:04}_1", id) : own;
}

void read_charts(const pugi::xml_node& music, const AssetLibrary& assets, Song& song)
{
    for (std::size_t chart = 0; chart < chart_count; ++chart) {
        const pugi::xml_node difficulty = music.find_child_by_attribute("difficulty", "attr", chart_names.at(chart));
        const int level = difficulty.child("difnum").text().as_int();
        if (level > 0) {
            song.charts.at(chart) = Chart{.level_image = dilemma::sub_screen::level_image(chart, level),
                .jacket_image = jacket_of(assets, song.id, chart),
                .effector_image = std::format("booth_song/ef_001_{:04}_{}", song.id, chart + 1),
                .illustrator_image = std::format("booth_song/il_001_{:04}_{}", song.id, chart + 1)};
        }
    }
}

Song read_song(const pugi::xml_node& music, const NamesById& names)
{
    const unsigned id = music.attribute("id").as_uint();
    Song song{.id = id,
        .title_reading = dilemma::sub_screen::half_width_reading(wide_from_shift_jis(info_of(music, "title_yomigana"))),
        .artist_reading
        = dilemma::sub_screen::half_width_reading(wide_from_shift_jis(info_of(music, "artist_yomigana"))),
        .title_image = std::format("booth_song/ti_001_{:04}", id),
        .artist_image = std::format("booth_song/ar_001_{:04}", id)};
    const auto known = names.find(id);
    if (known == names.end()) {
        song.title = plain_title(music);
    } else {
        song.title = known->second.title;
        song.artist = known->second.artist;
    }
    return song;
}

}

Songs read(const SongFiles& files, const AssetLibrary& assets)
{
    const NamesById names = read_names(files.names);
    const pugi::xml_document document = load_music_database(files.game);
    Songs songs;
    for (const pugi::xml_node& music : document.document_element().children("music")) {
        read_charts(music, assets, songs.emplace_back(read_song(music, names)));
    }
    return songs;
}

}
