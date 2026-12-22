#pragma once

#include "core/glide.h"
#include "core/memory.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <span>

namespace dilemma::gravity_wars::menu_motions {

enum class Holder : std::uint8_t {
    eax,
    ecx,
    ebp,
    esi,
    argument,
};

struct KeptRange {
    std::uintptr_t offset = 0;
    std::size_t size = 0;
};

inline constexpr std::uintptr_t drawn_from_fields = 0;

struct Motion {
    CodeSite step{};
    std::uintptr_t step_again = drawn_from_fields;
    Holder holder = Holder::eax;
    std::span<const Glide> glides;
    std::array<KeptRange, 2> kept;
    bool follows_clips = false;
    bool rows_follow_a_frame_later = false;
};

inline constexpr std::size_t most_motions = 16;

[[nodiscard]] std::span<const Motion> of_this_edition();

}
