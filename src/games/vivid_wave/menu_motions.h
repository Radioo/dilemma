#pragma once

#include "core/glide.h"
#include "core/memory.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace dilemma::vivid_wave::menu_motions {

struct KeptRange {
    std::uintptr_t offset = 0;
    std::size_t size = 0;
};

enum class DrawnBy : std::uint8_t {
    step,
    fields,
};

struct Motion {
    CodeSite step{};
    std::span<const Glide> glides;
    std::array<KeptRange, 2> kept;
    DrawnBy drawn_by = DrawnBy::step;
    bool follows_clips = false;
};

inline constexpr std::size_t motion_count = 12;

[[nodiscard]] std::span<const Motion, motion_count> all();

}
