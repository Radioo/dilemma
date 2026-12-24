#pragma once

#include <optional>

namespace dilemma::sub_screen {

[[nodiscard]] std::optional<wchar_t> voiced(wchar_t kana);
[[nodiscard]] std::optional<wchar_t> half_voiced(wchar_t kana);
[[nodiscard]] std::optional<wchar_t> resized(wchar_t kana);

}
