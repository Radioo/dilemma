#include "features/fast_slow_options.h"

#include <array>
#include <cstddef>

namespace dilemma::fast_slow_options {

namespace {

using near_timing::Grade;

constexpr std::array places{Place::standard, Place::upper_plus, Place::upper, Place::lower, Place::off};
constexpr std::array<std::optional<Grade>, 3> word_grades{Grade::near_hit, Grade::critical, std::nullopt};
constexpr std::array<std::optional<Grade>, 4> millisecond_grades{
    std::nullopt, Grade::near_hit, Grade::critical, Grade::exact};

Choices g_choices;

template <typename Values> int in_range(int choice, const Values& values)
{
    return choice >= 0 && static_cast<std::size_t>(choice) < values.size() ? choice : 0;
}

}

const Choices& choices()
{
    return g_choices;
}

void choose(const Choices& choices)
{
    g_choices = {.place = in_range(choices.place, places),
        .words = in_range(choices.words, word_grades),
        .milliseconds = in_range(choices.milliseconds, millisecond_grades),
        .swapped = choices.swapped != 0 ? 1 : 0};
}

int place_choice()
{
    return g_choices.place;
}

void choose_place(int place)
{
    Choices choices = g_choices;
    choices.place = place;
    choose(choices);
}

Place place()
{
    return places[static_cast<std::size_t>(g_choices.place)];
}

std::optional<Grade> words()
{
    return word_grades[static_cast<std::size_t>(g_choices.words)];
}

std::optional<Grade> milliseconds()
{
    return millisecond_grades[static_cast<std::size_t>(g_choices.milliseconds)];
}

bool swapped()
{
    return g_choices.swapped != 0;
}

}
