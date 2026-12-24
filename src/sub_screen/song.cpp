#include "sub_screen/song.h"

#include <algorithm>
#include <format>
#include <utility>

namespace dilemma::sub_screen {

namespace {

Song with_playable_charts(Song song, const PlayableCharts& playable)
{
    for (std::size_t each = 0; each < most_charts; ++each) {
        if (song.id >= song_id_limit || !playable[each].test(song.id)) {
            song.charts[each].reset();
        }
    }
    return song;
}

}

std::string level_image(std::size_t chart, int level)
{
    return std::format("dilemma_level_{}_{}", chart, level);
}

Songs with_playable_charts(const Songs& songs, const PlayableCharts& playable)
{
    Songs result;
    for (const Song& song : songs) {
        Song kept = with_playable_charts(song, playable);
        if (nearest_chart(kept, 0) != nullptr) {
            result.push_back(std::move(kept));
        }
    }
    return result;
}

const Chart* nearest_chart(const Song& song, std::size_t difficulty)
{
    const std::size_t wanted = std::min(difficulty, most_charts - 1);
    for (std::size_t each = wanted + 1; each > 0; --each) {
        if (song.charts[each - 1]) {
            return &*song.charts[each - 1];
        }
    }
    for (std::size_t each = wanted + 1; each < most_charts; ++each) {
        if (song.charts[each]) {
            return &*song.charts[each];
        }
    }
    return nullptr;
}

}
