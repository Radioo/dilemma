#pragma once

#include <cstdint>

namespace dilemma::song_tick {

struct Rules {
    std::int32_t hold_ahead;
    std::int32_t behind_frames;
    std::int32_t far_behind;
    bool starts_at_zero;
};

struct Progress {
    std::int32_t tick;
    std::int32_t behind;
};

[[nodiscard]] Progress next_frame(const Rules& rules, Progress progress, std::int32_t target);
[[nodiscard]] Progress next_update(const Rules& rules, Progress doubled, std::int32_t doubled_target, bool frame_start);
[[nodiscard]] std::int32_t next_target(std::int32_t doubled_target, std::uint32_t sound_ms);

}
