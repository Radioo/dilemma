#include "core/song_position.h"

#include <algorithm>

namespace dilemma::song_position {

std::int32_t heard_ms(std::int32_t played_ms, std::int32_t shift_ms)
{
    if (played_ms <= 0) {
        return played_ms;
    }
    return std::max(0, played_ms + shift_ms);
}

}
