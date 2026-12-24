#pragma once

#include "core/offset_text.h"
#include "features/play_offsets.h"

#include <array>
#include <optional>

namespace dilemma::offset_rows {

enum class Arrangement {
    stacked,
    side_by_side
};

struct Layout {
    float cell_pitch = 0.0F;
    float row_pitch = 0.0F;
    float text_scale = 0.0F;
    Arrangement arrangement = Arrangement::stacked;
    float column_gap = 0.0F;
};

struct RowClips {
    int row = 0;
    std::array<int, offset_text::offset_glyphs> glyphs{};
    std::optional<int> shown;
};

struct Rows {
    std::array<RowClips, play_offsets::settings> rows{};
};

[[nodiscard]] float width(const Layout& layout, bool audio_shown);
struct Placement {
    int container;
    float left;
    bool audio_shown;
};

void build(Rows& rows, const Layout& layout, const Placement& placement);
void show(Rows& rows);

}
