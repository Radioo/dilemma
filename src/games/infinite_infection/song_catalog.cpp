#include "games/infinite_infection/song_catalog.h"

#include "sub_screen/music_database.h"
#include "sub_screen/song_search.h"

#include <algorithm>
#include <array>
#include <format>
#include <string>
#include <string_view>

namespace dilemma::infinite_infection::song_catalog {

namespace {

using dilemma::sub_screen::AssetLibrary;
using dilemma::sub_screen::Chart;
using dilemma::sub_screen::half_width_reading;
using dilemma::sub_screen::Song;
using dilemma::sub_screen::Songs;

constexpr std::array chart_names{"novice", "advanced", "exhaust", "infinite"};
constexpr const char* no_jacket = "infection_jacket/jk_dummy";

struct SpecialLetter {
    wchar_t written = 0;
    wchar_t shown = 0;
};

constexpr std::array special_letters{
    SpecialLetter{.written = L'\u9F76', .shown = L'\u2661'},
    SpecialLetter{.written = L'\u9F72', .shown = L'\u2665'},
    SpecialLetter{.written = L'\u9F77', .shown = L'\u00E9'},
    SpecialLetter{.written = L'\u9F6A', .shown = L'\u2663'},
    SpecialLetter{.written = L'\u66E6', .shown = L'\u00E0'},
    SpecialLetter{.written = L'\u66E9', .shown = L'\u00E8'},
    SpecialLetter{.written = L'\u973B', .shown = L'\u2660'},
    SpecialLetter{.written = L'\u96AF', .shown = L'\u00A9'},
};

std::wstring words_of(const pugi::xml_node& node, const char* name)
{
    std::wstring words = dilemma::sub_screen::wide_from_shift_jis(node.child_value(name));
    for (const SpecialLetter& letter : special_letters) {
        std::ranges::replace(words, letter.written, letter.shown);
    }
    return words;
}

struct SongKey {
    unsigned version = 0;
    unsigned id = 0;
};

std::string jacket_of(const AssetLibrary& assets, const SongKey& song, std::size_t chart)
{
    for (std::size_t each = chart + 1; each > 0; --each) {
        std::string jacket = std::format("infection_jacket/jk_{:03}_{:04}_{}", song.version, song.id, each);
        if (!assets.image(jacket).empty()) {
            return jacket;
        }
    }
    return no_jacket;
}

Song read_song(const pugi::xml_node& music, const AssetLibrary& assets)
{
    const pugi::xml_node info = music.child("info");
    const SongKey key{.version = info.child("version").text().as_uint(), .id = music.attribute("id").as_uint()};
    Song song{.id = key.id,
        .title = words_of(info, "title_name"),
        .artist = words_of(info, "artist_name"),
        .title_reading = half_width_reading(words_of(info, "title_yomigana")),
        .artist_reading = half_width_reading(words_of(info, "artist_yomigana"))};
    for (std::size_t chart = 0; chart < chart_count; ++chart) {
        const pugi::xml_node difficulty = music.child("difficulty").child(chart_names.at(chart));
        const int level = difficulty.child("difnum").text().as_int();
        if (level > 0) {
            song.charts.at(chart) = Chart{.level_image = dilemma::sub_screen::level_image(chart, level),
                .jacket_image = jacket_of(assets, key, chart),
                .effector = words_of(difficulty, "effected_by"),
                .illustrator = words_of(difficulty, "illustrator")};
        }
    }
    return song;
}

}

Songs read(const std::filesystem::path& file, const AssetLibrary& assets)
{
    const pugi::xml_document document = dilemma::sub_screen::load_music_database(file);
    Songs songs;
    for (const pugi::xml_node& music : document.document_element().children("music")) {
        songs.push_back(read_song(music, assets));
    }
    return songs;
}

}
