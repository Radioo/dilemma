#include "games/gravity_wars/lane_speed.h"

#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/player_params.h"
#include "games/gravity_wars/scene_ids.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::gravity_wars::lane_speed {

namespace {

using player_params::Param;

constexpr std::uintptr_t hi_speed_in_work = 0x1B0;
constexpr PerEdition<game::Global<double>> song_hi_speed{
    .gravity_wars{0x87C7190 + hi_speed_in_work}, .heavenly_haven{0x8810EB8 + hi_speed_in_work}};
constexpr int param_per_tenth = 10'000'000;
constexpr int rounding_margin = 1'000;
constexpr int param_per_whole = 100'000'000;
constexpr int unset_tenths = 10;

int param_of(int tenths)
{
    return tenths * param_per_tenth + rounding_margin;
}

bool in_song()
{
    return scene_id::current->get() == scene_id::scenes->song;
}

}

int tenths()
{
    const int param = in_song() ? static_cast<int>(song_hi_speed->get() * param_per_whole + rounding_margin)
                                : player_params::get(Param::lane_speed);
    return param == 0 ? unset_tenths : param / param_per_tenth;
}

void set_tenths(int tenths)
{
    player_params::set(Param::lane_speed, param_of(tenths));
    if (in_song()) {
        song_hi_speed->set(static_cast<double>(param_of(tenths)) / param_per_whole);
    } else {
        player_params::set(Param::lane_speed_lock, 0);
    }
}

}
