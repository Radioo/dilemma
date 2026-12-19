#pragma once

#include "core/approach.h"
#include "core/memory.h"

#include <cstddef>
#include <cstdint>

namespace dilemma {

enum class GlideTarget : std::uint8_t {
    rest,
    whole,
    real,
};

struct Glide {
    std::uintptr_t value = 0;
    GlideTarget target_kind = GlideTarget::rest;
    std::uintptr_t target = 0;
    Approach approach;
    double settled = 0.0;
    std::size_t axes = 1;
    std::uintptr_t wheel_positions = 0;
    bool stops_at_negative_target = false;
};

[[nodiscard]] bool glides(const Glide& glide, std::uintptr_t object);
void rewind_to_half_a_frame_ahead(const Glide& glide, std::uintptr_t object);
void rewind_to_half_a_frame_behind(const Glide& glide, std::uintptr_t object);
void rewind_a_frame(const Glide& glide, std::uintptr_t object);
void advance_half_a_frame(const Glide& glide, std::uintptr_t object);

}
