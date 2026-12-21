#pragma once

#include <cstdint>

namespace dilemma::song_position {

[[nodiscard]] std::int32_t heard_ms(std::int32_t played_ms, std::int32_t shift_ms);

}
