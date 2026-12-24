#include "features/sub_screen_settings.h"

#include "core/lane_speed.h"
#include "features/fast_slow_options.h"
#include "features/profile_settings.h"

#include <algorithm>
#include <array>
#include <cstddef>

namespace dilemma::sub_screen_settings {

namespace {

using fast_slow_options::Choices;
using sub_screen::Change;
using sub_screen::Setting;
using sub_screen::Settings;
using sub_screen::SettingState;

constexpr std::array place_of_row{1, 2, 0, 3, 4};
constexpr std::array milliseconds_of_row{3, 2, 1, 0};
constexpr std::array words_of_row{1, 0, 2};

template <std::size_t Rows> SettingState row_of(int choice, const std::array<int, Rows>& choices)
{
    const auto row = std::ranges::find(choices, choice) - choices.begin();
    return {.value = static_cast<int>(row), .most = static_cast<int>(Rows) - 1};
}

SettingState offset_state(const GameOffsets& offsets, const GameValue& offset, bool available)
{
    return {.value = offset.get(),
        .least = -offsets.limit,
        .most = offsets.limit,
        .available = available,
        .unit = offsets.unit};
}

void choose(int Choices::* choice, int value)
{
    Choices choices = fast_slow_options::choices();
    choices.*choice = value;
    fast_slow_options::choose(choices);
}

}

bool always()
{
    return true;
}

Settings current(const GameSettings& game)
{
    const Choices& choices = fast_slow_options::choices();
    const bool headphones_in = game.headphones_plugged_in();
    Settings settings;
    settings[Setting::judgement_place] = row_of(game.judgement_place.get(), place_of_row);
    settings[Setting::judgement_milliseconds] = row_of(choices.milliseconds, milliseconds_of_row);
    settings[Setting::judgement_kinds] = row_of(choices.words, words_of_row);
    settings[Setting::judgement_swapped] = {.value = choices.swapped, .most = 1};
    settings[Setting::headphones] = {.value = game.headphone_level(),
        .most = headphones_in ? game.loudest_headphones : 0,
        .available = headphones_in};
    settings[Setting::sound_offset] = offset_state(game.offsets, game.offsets.sound, game.offsets.sound_works());
    settings[Setting::picture_offset] = offset_state(game.offsets, game.offsets.picture, true);
    settings[Setting::lane_speed] = {
        .value = game.lane_speed_tenths.get(), .least = lane_speed::slowest_tenths, .most = lane_speed::fastest_tenths};
    return settings;
}

void apply(const GameSettings& game, const Change& change)
{
    const auto row = static_cast<std::size_t>(change.value);
    switch (change.setting) {
    case Setting::judgement_place:
        game.judgement_place.set(place_of_row.at(row));
        break;
    case Setting::judgement_milliseconds:
        choose(&Choices::milliseconds, milliseconds_of_row.at(row));
        break;
    case Setting::judgement_kinds:
        choose(&Choices::words, words_of_row.at(row));
        break;
    case Setting::judgement_swapped:
        choose(&Choices::swapped, change.value);
        break;
    case Setting::headphones:
        game.set_headphone_level(change.value);
        break;
    case Setting::sound_offset:
        game.offsets.sound.set(change.value);
        break;
    case Setting::picture_offset:
        game.offsets.picture.set(change.value);
        break;
    case Setting::lane_speed:
        game.lane_speed_tenths.set(change.value);
        break;
    }
    profile_settings::remember();
}

}
