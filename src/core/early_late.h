#pragma once

#include <cstdint>

namespace dilemma::early_late {

inline constexpr std::int32_t widest_critical = 2;
inline constexpr std::int32_t widest_near = 8;

struct WantedWords {
    bool nears = false;
    bool criticals = false;
};

[[nodiscard]] std::int32_t offset_with_word(std::int32_t offset, WantedWords wanted);
[[nodiscard]] int early_milliseconds(std::int32_t offset);
[[nodiscard]] int other_order_of_places(int place);

}
