#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::song_position {

[[nodiscard]] std::int32_t heard_ms(std::int32_t played_ms, std::int32_t shift_ms);
[[nodiscard]] std::int32_t output_shift_ms(double ms_until_mixed_is_heard);

class HeardStart {
public:
    [[nodiscard]] double steady(double observed_ms, std::int32_t position_ms);

private:
    static constexpr std::size_t readings = 3;

    std::array<double, readings> m_recent{};
    std::size_t m_count = 0;
    std::int32_t m_last_position_ms = 0;
};

}
