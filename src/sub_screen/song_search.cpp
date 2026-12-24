#include "sub_screen/song_search.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <limits>
#include <ranges>
#include <utility>

namespace dilemma::sub_screen {

namespace {

constexpr float start_bonus = 2.0F;
constexpr wchar_t first_wide = 0x80;
constexpr wchar_t first_half_width_kana = 0xFF61;
constexpr wchar_t last_half_width_kana = 0xFF9F;

struct Match {
    std::size_t song = 0;
    float score = 0.0F;
};

bool is_narrow(wchar_t letter)
{
    return letter < first_wide || (letter >= first_half_width_kana && letter <= last_half_width_kana);
}

float room_of(std::wstring_view text)
{
    const auto narrow = std::ranges::count_if(text, is_narrow);
    return static_cast<float>(2 * std::ssize(text) - narrow);
}

std::wstring mapped(std::wstring_view text, DWORD mapping)
{
    if (text.empty()) {
        return {};
    }
    const auto length = static_cast<int>(text.size());
    const auto map_into = [&](wchar_t* target, int room) {
        return LCMapStringEx(L"ja-JP", mapping, text.data(), length, target, room, nullptr, nullptr, 0);
    };
    std::wstring result(static_cast<std::size_t>(map_into(nullptr, 0)), L'\0');
    map_into(result.data(), static_cast<int>(result.size()));
    return result;
}

std::wstring upper_case_hiragana(std::wstring_view text)
{
    std::wstring result = mapped(text, LCMAP_HIRAGANA);
    for (wchar_t& letter : result) {
        if (letter >= L'a' && letter <= L'z') {
            letter = static_cast<wchar_t>(letter - L'a' + L'A');
        }
    }
    return result;
}

float score_at(std::size_t position, std::wstring_view word, std::wstring_view text)
{
    if (word.empty() || position == std::wstring_view::npos) {
        return 0.0F;
    }
    const float share = room_of(word) / (room_of(word) + room_of(text));
    return position == 0 ? share * start_bonus : share;
}

float song_score(const Song& song, std::wstring_view word)
{
    return std::max({reading_score(word, song.title_reading), reading_score(word, song.artist_reading),
        name_score(word, song.title), name_score(word, song.artist)});
}

float words_score(const Song& song, std::wstring_view words)
{
    float best = 0.0F;
    for (const auto part : std::views::split(words, L' ')) {
        const std::wstring_view word(part);
        if (word.empty()) {
            continue;
        }
        const float score = song_score(song, word);
        if (score <= 0.0F) {
            return 0.0F;
        }
        best = std::max(best, score);
    }
    return best;
}

bool same_score(float first, float second)
{
    return std::abs(first - second) <= std::numeric_limits<float>::epsilon() * std::max(first, second);
}

}

std::wstring half_width_reading(std::wstring_view text)
{
    return mapped(mapped(text, LCMAP_KATAKANA), LCMAP_HALFWIDTH);
}

float reading_score(std::wstring_view word, std::wstring_view reading)
{
    const std::wstring sought = half_width_reading(word);
    return score_at(reading.find(sought), sought, reading);
}

float name_score(std::wstring_view word, std::wstring_view name)
{
    std::wstring sought_in = upper_case_hiragana(name);
    if (word.size() == 1 && is_narrow(word.front())) {
        std::erase_if(sought_in, [](wchar_t letter) { return !is_narrow(letter); });
    }
    return score_at(sought_in.find(word), word, name);
}

std::vector<std::size_t> find_songs(const Songs& songs, std::wstring_view words)
{
    std::vector<Match> matches;
    for (std::size_t index = 0; index < songs.size(); ++index) {
        const float score = words_score(songs[index], words);
        if (score > 0.0F) {
            matches.push_back({.song = index, .score = score});
        }
    }
    std::ranges::stable_sort(matches, [&](const Match& first, const Match& second) {
        return same_score(first.score, second.score)
            ? songs[first.song].title_reading < songs[second.song].title_reading
            : first.score > second.score;
    });
    return matches | std::views::transform(&Match::song) | std::ranges::to<std::vector>();
}

}
