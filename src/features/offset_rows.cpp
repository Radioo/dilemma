#include "features/offset_rows.h"

#include "features/afp_clips.h"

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

constexpr offset_text::Font moji_font{.digits
    = {"moji_00", "moji_01", "moji_02", "moji_03", "moji_04", "moji_05", "moji_06", "moji_07", "moji_08", "moji_09"},
    .plus = "moji_plus",
    .minus = "moji_minus"};
constexpr int label_cells = 5;
constexpr int ones_cell = label_cells + 3;
constexpr int first_value_cell = ones_cell + 1 - static_cast<int>(offset_text::offset_glyphs);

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

void show_value(RowClips& clips, int value)
{
    if (clips.shown == value) {
        return;
    }
    clips.shown = value;
    const offset_text::Text text = offset_text::of(value);
    const std::size_t blank = clips.glyphs.size() - text.count;
    for (std::size_t cell = 0; cell < clips.glyphs.size(); ++cell) {
        afp_clips::set_visible(clips.glyphs[cell], cell >= blank);
        if (cell >= blank) {
            afp_clips::show_bitmap(clips.glyphs[cell], offset_text::sprite_of(moji_font, text.glyphs[cell - blank]));
        }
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
        for (std::size_t cell = 0; cell < clips.glyphs.size(); ++cell) {
            const int offset = static_cast<int>(cell);
            clips.glyphs[cell] = glyph(clips.row, first_value_cell + offset, label_cells + offset, layout);
        }
        clips.shown.reset();
    }
}

void show(Rows& rows)
{
    for (std::size_t r = 0; r < play_offsets::settings; ++r) {
        show_value(rows.rows[r], play_offsets::value(r));
    }
}

}
