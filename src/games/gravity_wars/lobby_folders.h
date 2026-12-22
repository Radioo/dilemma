#pragma once

#include <cstdint>

namespace dilemma::gravity_wars::lobby_folders {

struct WantedSong {
    std::uint32_t song = 0;
    std::uint32_t difficulty = 0;
};

[[nodiscard]] bool install();
[[nodiscard]] bool lists_songs(std::uintptr_t scene);
[[nodiscard]] bool open_all_songs(std::uintptr_t scene, const WantedSong& wanted);
void forget();

}
