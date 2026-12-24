#pragma once

#include "games/gravity_wars/edition.h"
#include "hook/game_module.h"

#include <cstdint>

namespace dilemma::gravity_wars::scene_id {

struct Scenes {
    std::int32_t title = 0;
    std::int32_t title_warning = 0;
    std::int32_t title_movie = 0;
    std::int32_t result = 0;
    std::int32_t total_result = 0;
    std::int32_t music_select = 0;
    std::int32_t song = 0;
    std::int32_t demo_play = 0;
    std::int32_t demo_tutorial = 0;
    std::int32_t card_out = 0;
};

inline constexpr PerEdition<game::Global<std::int32_t>> current{.gravity_wars{0x2EBC38}, .heavenly_haven{0x367D74}};

inline constexpr PerEdition<Scenes> scenes{
    .gravity_wars{.title = 13,
        .title_warning = 15,
        .title_movie = 16,
        .result = 17,
        .total_result = 18,
        .music_select = 19,
        .song = 20,
        .demo_play = 21,
        .demo_tutorial = 22,
        .card_out = 38},
    .heavenly_haven{.title = 12,
        .title_warning = 13,
        .title_movie = 14,
        .result = 15,
        .total_result = 16,
        .music_select = 17,
        .song = 18,
        .demo_play = 19,
        .demo_tutorial = 20,
        .card_out = 35},
};

}
