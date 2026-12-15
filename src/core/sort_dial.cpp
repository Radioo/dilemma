#include "core/sort_dial.h"

#include <algorithm>
#include <cstdlib>

namespace dilemma::sort_dial {

namespace {

constexpr std::int32_t notch_units = 16;
constexpr std::int32_t half_notch = 8;
constexpr std::int32_t glide_frames = 4;

std::int32_t next_step(const Turn& turn)
{
    const std::int32_t step = std::abs(turn.remainder) < glide_frames ? turn.remainder : turn.remainder / glide_frames;
    return step != 0 ? step : turn.last_step;
}

}

std::int32_t half_way_position(const Turn& turn)
{
    if (turn.position == 0) {
        return 0;
    }
    const std::int32_t half_way = turn.position + next_step(turn) / 2;
    return turn.position < half_notch ? std::clamp(half_way, 1, half_notch - 1)
                                      : std::clamp(half_way, half_notch, notch_units - 1);
}

}
