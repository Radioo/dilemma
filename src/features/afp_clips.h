#pragma once

#include "core/afp_math.h"
#include "core/cut_rects.h"

#include <windows.h>

#include <array>
#include <optional>

namespace dilemma::afp_clips {

using Color = afp_math::Color;

struct Objects {
    bool (*valid)(int clip);
    std::optional<int> (*parent)(int clip);
};

bool install(HMODULE libafp, const Objects& objects);
[[nodiscard]] int find(int layer, const char* name);
[[nodiscard]] bool valid(int clip);
[[nodiscard]] std::optional<int> parent(int clip);
[[nodiscard]] int root(int clip);
[[nodiscard]] int create(int parent, const char* name, int depth);
void show_bitmap(int clip, const char* bitmap);
void set_position(int clip, float x, float y);
void set_scale(int clip, float scale);
void set_matrix(int clip, const afp_math::Matrix& matrix);
void set_color(int clip, const Color& color);
void set_visible(int clip, bool visible);
void set_additive(int clip);
void set_mask(int clip, const CutRect& rect);
[[nodiscard]] afp_math::Matrix matrix_of(int clip);
[[nodiscard]] std::array<float, 2> anchor_of(int clip);
[[nodiscard]] Color color_of(int clip);
[[nodiscard]] bool is_shown(int clip);

}
