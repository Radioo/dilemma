#pragma once

#include "features/near_timing.h"

#include <optional>

namespace dilemma::fast_slow_options {

enum class Place {
    standard,
    upper_plus,
    upper,
    lower,
    off
};

struct Choices {
    int place = 0;
    int words = 0;
    int milliseconds = 0;
    int swapped = 0;

    bool operator==(const Choices&) const = default;
};

[[nodiscard]] const Choices& choices();
void choose(const Choices& choices);
[[nodiscard]] int place_choice();
void choose_place(int place);

[[nodiscard]] Place place();
[[nodiscard]] std::optional<near_timing::Grade> words();
[[nodiscard]] std::optional<near_timing::Grade> milliseconds();
[[nodiscard]] bool swapped();

}
