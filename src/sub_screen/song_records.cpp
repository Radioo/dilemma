#include "sub_screen/song_records.h"

#include "sub_screen/music_database.h"
#include "sub_screen/song_search.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <format>
#include <utility>

namespace dilemma::sub_screen {

namespace {

constexpr std::array<const char*, most_charts> chart_names{"novice", "advanced", "exhaust", "infinite", "maximum"};
constexpr wchar_t old_long_o = L'\u9A6A';
constexpr wchar_t long_o = L'\u745F';
constexpr std::size_t infinite_chart = 3;
constexpr std::size_t maximum_chart = 4;
constexpr std::size_t gravity_level = 4;
constexpr std::size_t heavenly_level = 5;
constexpr std::size_t maximum_level = 6;
constexpr std::size_t vivid_level = 7;
constexpr unsigned gravity_version = 3;
constexpr unsigned heavenly_version = 4;
constexpr unsigned vivid_version = 5;

std::size_t level_kind(std::size_t chart, unsigned infinite_version)
{
    if (chart == maximum_chart) {
        return maximum_level;
    }
    if (chart != infinite_chart) {
        return chart;
    }
    switch (infinite_version) {
    case gravity_version:
        return gravity_level;
    case heavenly_version:
        return heavenly_level;
    case vivid_version:
        return vivid_level;
    default:
        return infinite_chart;
    }
}

std::wstring words_of(const pugi::xml_node& node, const char* name)
{
    std::wstring words = wide_from_shift_jis(node.child_value(name));
    std::ranges::replace(words, old_long_o, long_o);
    return words;
}

class RecordReader {
public:
    RecordReader(const SongRecords& records, const AssetLibrary& assets) : m_records(&records), m_assets(&assets) {}

    [[nodiscard]] Song read(const pugi::xml_node& music) const
    {
        const pugi::xml_node info = music.child("info");
        const SongKey key{.version = info.child("version").text().as_uint(),
            .id = music.attribute("id").as_uint(),
            .name = info.child_value("ascii")};
        Song song{.id = key.id,
            .title = words_of(info, "title_name"),
            .artist = words_of(info, "artist_name"),
            .title_reading = half_width_reading(words_of(info, "title_yomigana")),
            .artist_reading = half_width_reading(words_of(info, "artist_yomigana"))};
        const unsigned infinite_version = info.child("inf_ver").text().as_uint();
        for (std::size_t chart = 0; chart < most_charts; ++chart) {
            const pugi::xml_node difficulty = music.child("difficulty").child(chart_names.at(chart));
            const int level = difficulty.child("difnum").text().as_int();
            if (level > 0) {
                const Jacket jacket = jacket_of(key, chart);
                song.charts.at(chart) = Chart{.level_image = level_image(level_kind(chart, infinite_version), level),
                    .jacket_image = jacket.image,
                    .large_jacket = jacket.large_file,
                    .effector = words_of(difficulty, "effected_by"),
                    .illustrator = words_of(difficulty, "illustrator")};
            }
        }
        return song;
    }

private:
    struct Jacket {
        std::string image;
        std::string large_file;
    };

    [[nodiscard]] std::string large_jacket_of(const SongKey& song, std::size_t chart) const
    {
        if (m_records->large_jacket == nullptr) {
            return {};
        }
        const std::filesystem::path data = m_records->file.parent_path().parent_path();
        return (data / m_records->large_jacket(song, chart)).string();
    }

    [[nodiscard]] Jacket jacket_of(const SongKey& song, std::size_t chart) const
    {
        for (std::size_t each = chart + 1; each > 0; --each) {
            std::string jacket = m_records->jacket_prefix + m_records->jacket_name(song, each);
            if (!m_assets->image(jacket).empty()) {
                return {.image = std::move(jacket), .large_file = large_jacket_of(song, each)};
            }
        }
        return {.image = m_records->no_jacket};
    }

    const SongRecords* m_records;
    const AssetLibrary* m_assets;
};

}

std::string jacket_with_version(const SongKey& song, std::size_t chart)
{
    return std::format("jk_{:03}_{:04}_{}", song.version, song.id, chart);
}

std::string large_jacket_with_version(const SongKey& song, std::size_t chart)
{
    return std::format("graphics/jk/{}_b.ifs", jacket_with_version(song, chart));
}

Songs read_song_records(const SongRecords& records, const AssetLibrary& assets)
{
    const pugi::xml_document document = load_music_database(records.file);
    const RecordReader reader(records, assets);
    Songs songs;
    for (const pugi::xml_node& music : document.document_element().children("music")) {
        songs.push_back(reader.read(music));
    }
    return songs;
}

}
