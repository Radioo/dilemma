#pragma once

#include "core/afp_math.h"
#include "core/offset_text.h"

#include <cstdint>

namespace dilemma::gravity_wars::hud_glyphs {

inline constexpr offset_text::Font font{
    .digits = {"h_hi_bpm_00", "h_hi_bpm_01", "h_hi_bpm_02", "h_hi_bpm_03", "h_hi_bpm_04", "h_hi_bpm_05", "h_hi_bpm_06",
        "h_hi_bpm_07", "h_hi_bpm_08", "h_hi_bpm_09"},
    .plus = "h_hi_bpm_plus",
    .minus = "h_hi_bpm_minus"};

[[nodiscard]] int priority_over(std::uintptr_t panel);
[[nodiscard]] std::uintptr_t create(int priority, float scale);
void release(std::uintptr_t glyph);
void show_sprite(std::uintptr_t glyph, const char* sprite);
void set_visible(std::uintptr_t layer, bool visible);
void set_position(std::uintptr_t layer, std::int32_t x, std::int32_t y);
void set_multiply(std::uintptr_t layer, const afp_math::Channels& color);
void set_add(std::uintptr_t layer, const afp_math::Channels& color);

}
