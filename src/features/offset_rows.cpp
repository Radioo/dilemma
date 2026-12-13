#include "features/offset_rows.h"
#include "core/units.h"

#include "features/afp_clips.h"

#include <cstdlib>

namespace dilemma::offset_rows {

namespace {

constexpr std::size_t label_letters = 5;

struct Label {
    const char* name;
    std::array<const char*, label_letters> letters;
};

constexpr std::array<Label, play_offsets::settings> labels{
    Label{"audio", {"moji_a", "moji_u", "moji_d", "moji_i", "moji_o"}},
    Label{"video", {"moji_v", "moji_i", "moji_d", "moji_e", "moji_o"}},
};

constexpr std::array<const char*, 10> digit_bitmaps{
    "moji_00",
    "moji_01",
    "moji_02",
    "moji_03",
    "moji_04",
    "moji_05",
    "moji_06",
    "moji_07",
    "moji_08",
    "moji_09",
};
constexpr const char* plus = "moji_plus";
constexpr const char* minus = "moji_minus";
constexpr int label_cells = 5;
constexpr int ones_cell = label_cells + 3;

float row_width(const Layout& layout)
{
    return layout.cell_pitch * layout.text_scale * static_cast<float>(ones_cell + 1);
}

int glyph(int row, int cell, int depth, const Layout& layout)
{
    const int clip = afp_clips::create(row, "g", depth);
    afp_clips::set_position(clip, layout.cell_pitch * static_cast<float>(cell), 0.0F);
    return clip;
}

void show_value(RowClips& clips, int value, const Layout& layout)
{
    if (clips.shown == value) {
        return;
    }
    clips.shown = value;
    const int size = std::abs(value);
    const bool two_digits = size >= units::decimal_base;
    afp_clips::show_bitmap(clips.ones, digit_bitmaps[static_cast<std::size_t>(size % units::decimal_base)]);
    afp_clips::set_visible(clips.tens, two_digits);
    if (two_digits) {
        afp_clips::show_bitmap(clips.tens, digit_bitmaps[static_cast<std::size_t>(size / units::decimal_base)]);
    }
    afp_clips::set_visible(clips.sign, value != 0);
    if (value != 0) {
        afp_clips::show_bitmap(clips.sign, value > 0 ? plus : minus);
        afp_clips::set_position(
            clips.sign, layout.cell_pitch * static_cast<float>(ones_cell - (two_digits ? 2 : 1)), 0.0F);
    }
}

}

float width(const Layout& layout, bool audio_shown)
{
    const float row = row_width(layout);
    if (layout.arrangement == Arrangement::stacked || !audio_shown) {
        return row;
    }
    return row * static_cast<float>(play_offsets::settings)
        + layout.column_gap * static_cast<float>(play_offsets::settings - 1);
}

void build(Rows& rows, const Layout& layout, const Placement& placement)
{
    const auto [container, left, audio_shown] = placement;
    int line = 0;
    for (std::size_t r = 0; r < play_offsets::settings; ++r) {
        const bool shown = r != play_offsets::audio || audio_shown;
        RowClips& clips = rows.rows[r];
        clips.row = afp_clips::create(container, labels[r].name, static_cast<int>(r));
        if (layout.arrangement == Arrangement::stacked) {
            afp_clips::set_position(clips.row, left, layout.row_pitch * static_cast<float>(line));
        } else {
            afp_clips::set_position(
                clips.row, left + (row_width(layout) + layout.column_gap) * static_cast<float>(line), 0.0F);
        }
        afp_clips::set_scale(clips.row, layout.text_scale);
        afp_clips::set_visible(clips.row, shown);
        line += shown ? 1 : 0;
        for (int i = 0; i < label_cells; ++i) {
            afp_clips::show_bitmap(glyph(clips.row, i, i, layout), labels[r].letters[static_cast<std::size_t>(i)]);
        }
        clips.sign = glyph(clips.row, ones_cell - 2, label_cells, layout);
        clips.tens = glyph(clips.row, ones_cell - 1, label_cells + 1, layout);
        clips.ones = glyph(clips.row, ones_cell, label_cells + 2, layout);
        clips.shown.reset();
    }
}

void show(Rows& rows, const Layout& layout)
{
    for (std::size_t r = 0; r < play_offsets::settings; ++r) {
        show_value(rows.rows[r], play_offsets::value(r), layout);
    }
}

}
