#pragma once

namespace dilemma::vivid_wave::timing_offsets {

inline constexpr int limit = 16;

[[nodiscard]] bool matches_build();
[[nodiscard]] int picture();
void set_picture(int offset);
[[nodiscard]] bool sound_works();
[[nodiscard]] int sound();
void set_sound(int offset);

}
