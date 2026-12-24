#pragma once

#include <cstddef>
#include <variant>
#include <vector>

namespace dilemma::sub_screen {

enum class Cue {
    key,
    erase,
    pad_open,
    close,
    page_open,
    choose,
    slide
};

enum class Setting {
    judgement_place,
    judgement_milliseconds,
    judgement_kinds,
    judgement_swapped,
    headphones,
    sound_offset,
    picture_offset,
    lane_speed
};

inline constexpr std::size_t setting_count = 8;

struct PressKey {
    int key = 0;

    bool operator==(const PressKey&) const = default;
};

struct Change {
    Setting setting{};
    int value = 0;

    bool operator==(const Change&) const = default;
};

struct ChooseSong {
    std::size_t id = 0;

    bool operator==(const ChooseSong&) const = default;
};

using Request = std::variant<Cue, PressKey, Change, ChooseSong>;
using Requests = std::vector<Request>;

}
