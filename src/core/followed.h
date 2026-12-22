#pragma once

#include <cstdint>
#include <optional>
#include <utility>

namespace dilemma {

struct Followed {
    std::optional<std::int32_t> before;
    std::optional<std::int32_t> now;

    void start_frame() { before = std::exchange(now, std::nullopt); }
    [[nodiscard]] std::int32_t last_step() const { return before && now ? *now - *before : 0; }
};

}
