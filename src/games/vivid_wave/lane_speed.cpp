#include "games/vivid_wave/lane_speed.h"

#include "core/memory.h"
#include "games/vivid_wave/player_settings.h"
#include "games/vivid_wave/song_layout.h"
#include "games/vivid_wave/song_play.h"

#include <cstdint>

namespace dilemma::vivid_wave::lane_speed {

namespace {

constexpr int value_per_tenth = 10'000'000;
constexpr int rounding_margin = 1'000;
constexpr int value_per_whole = 100'000'000;
constexpr int unset_tenths = 10;

int value_of(int tenths)
{
    return tenths * value_per_tenth + rounding_margin;
}

std::uintptr_t song_work()
{
    const std::uintptr_t play = song_play::current();
    return play == 0 ? 0 : song_layout::play::work.get(play);
}

}

int tenths()
{
    const std::uintptr_t work = song_work();
    const int value = work != 0
        ? static_cast<int>(song_layout::work::hi_speed.get(work) * value_per_whole + rounding_margin)
        : player_settings::get(player_settings::lane_speed);
    return value == 0 ? unset_tenths : value / value_per_tenth;
}

void set_tenths(int tenths)
{
    player_settings::set(player_settings::lane_speed, value_of(tenths));
    if (const std::uintptr_t work = song_work(); work != 0) {
        song_layout::work::hi_speed.set(work, static_cast<double>(value_of(tenths)) / value_per_whole);
    } else {
        player_settings::set(player_settings::lane_speed_lock, 0);
    }
}

}
