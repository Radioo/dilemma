#pragma once

#include <cstdint>

namespace dilemma::gravity_wars::player_params {

enum class Param : std::uint8_t {
    lane_speed_lock = 0,
    lane_speed = 1,
    judgement_place = 4
};

[[nodiscard]] bool matches_build();
[[nodiscard]] int get(Param param);
void set(Param param, int value);
[[nodiscard]] std::uintptr_t settings_in_heavenly_haven();

}
