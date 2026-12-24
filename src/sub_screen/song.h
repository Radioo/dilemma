#pragma once

#include <array>
#include <bitset>
#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace dilemma::sub_screen {

inline constexpr std::size_t most_charts = 5;
inline constexpr std::size_t song_id_limit = 4096;

struct Chart {
    std::string level_image;
    std::string jacket_image;
    std::string large_jacket;
    std::string effector_image;
    std::string illustrator_image;
    std::wstring effector;
    std::wstring illustrator;
};

struct Song {
    std::size_t id = 0;
    std::wstring title;
    std::wstring artist;
    std::wstring title_reading;
    std::wstring artist_reading;
    std::string title_image;
    std::string artist_image;
    std::array<std::optional<Chart>, most_charts> charts;
};

using Songs = std::vector<Song>;
using SongIds = std::bitset<song_id_limit>;
using PlayableCharts = std::array<SongIds, most_charts>;

[[nodiscard]] std::string level_image(std::size_t chart, int level);
[[nodiscard]] Songs with_playable_charts(const Songs& songs, const PlayableCharts& playable);
[[nodiscard]] const Chart* nearest_chart(const Song& song, std::size_t difficulty);

}
