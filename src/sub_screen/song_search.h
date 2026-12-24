#pragma once

#include "sub_screen/song.h"

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace dilemma::sub_screen {

[[nodiscard]] std::wstring half_width_reading(std::wstring_view text);
[[nodiscard]] float reading_score(std::wstring_view word, std::wstring_view reading);
[[nodiscard]] float name_score(std::wstring_view word, std::wstring_view name);
[[nodiscard]] std::vector<std::size_t> find_songs(const Songs& songs, std::wstring_view words);

}
