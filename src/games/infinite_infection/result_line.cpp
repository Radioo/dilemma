#include "games/infinite_infection/result_line.h"

#include "core/afp_math.h"
#include "core/cut_rects.h"
#include "core/glyph_line.h"
#include "core/units.h"
#include "features/afp_clips.h"
#include "features/fast_slow_style.h"
#include "features/near_timing.h"
#include "games/infinite_infection/afp_objects.h"
#include "games/infinite_infection/game_layout.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <optional>
#include <vector>

namespace dilemma::infinite_infection::result_line {

namespace {

namespace character {
constexpr int frame_outline = 293;
constexpr int frame_fill = 290;
}

constexpr std::size_t frames = 2;
constexpr std::size_t chain_frame = 1;
constexpr const char* chain_digit_clip = "chain_1_usr";

constexpr float box_squash = 0.72F;
constexpr float box_gap = 3.0F;

constexpr float text_height = 9.0F;
constexpr glyph_line::Cell letter_cell{.width = 6.0F, .height = text_height};
constexpr glyph_line::Cell digit_cell{.width = 5.6F, .height = text_height};
constexpr float letter_pitch = 7.0F;
constexpr float digit_pitch = 6.0F;
constexpr float label_gap = 2.0F;
constexpr float count_gap = 5.0F;

enum class Look {
    plain,
    painted_white,
    upside_down
};

struct Letter {
    const char* bitmap;
    CutRect ink;
    Look look = Look::plain;
};

constexpr std::size_t letters = 4;
using Word = std::array<Letter, letters>;

constexpr Letter letter_s{.bitmap = "hantei_s", .ink = {2, 2, 28, 27}};
constexpr std::array<Word, near_timing::timings> words{
    Word{Letter{.bitmap = "haitei_p_f", .ink = {4, 4, 30, 31}, .look = Look::painted_white},
        Letter{.bitmap = "hantei_a", .ink = {2, 2, 28, 27}}, letter_s,
        Letter{.bitmap = "hantei_t", .ink = {0, 2, 32, 27}}},
    Word{letter_s, Letter{.bitmap = "hantei_l", .ink = {3, 0, 25, 27}},
        Letter{.bitmap = "hantei_o", .ink = {2, 2, 28, 27}},
        Letter{.bitmap = "hantei_m", .ink = {2, 2, 28, 27}, .look = Look::upside_down}},
};

constexpr fast_slow_style::Tone white{1.0F, 1.0F, 1.0F};
constexpr std::size_t copies = 6;
constexpr std::array<const char*, copies> copy_names{"copy_1", "copy_2", "copy_3", "copy_4", "copy_5", "copy_6"};
constexpr std::array<std::array<float, 2>, copies> copy_offsets{{
    {-1.0F / 3.0F, -0.25F},
    {0.0F, -0.25F},
    {1.0F / 3.0F, -0.25F},
    {-1.0F / 3.0F, 0.25F},
    {0.0F, 0.25F},
    {1.0F / 3.0F, 0.25F},
}};
constexpr afp_math::Color copy_share{{1.0F, 1.0F, 1.0F, 1.0F / static_cast<float>(copies)}, {0.0F, 0.0F, 0.0F, 0.0F}};

constexpr std::array<const char*, near_timing::timings> word_names{"fast", "slow"};
constexpr std::array<const char*, letters> letter_names{"letter_1", "letter_2", "letter_3", "letter_4"};

constexpr std::size_t digits = 4;
constexpr int max_count = 9999;
constexpr std::array<std::array<const char*, digits>, near_timing::timings> digit_names{{
    {"fast_thousands", "fast_hundreds", "fast_tens", "fast_ones"},
    {"slow_thousands", "slow_hundreds", "slow_tens", "slow_ones"},
}};

struct Digit {
    const char* bitmap;
    CutRect ink;
};

constexpr CutRect low_digit{0, 2, 24, 22};
constexpr CutRect high_digit{0, 0, 24, 24};
constexpr std::array<Digit, 10> digit_shapes{{
    {"chain_0", low_digit},
    {"chain_1", low_digit},
    {"chain_2", high_digit},
    {"chain_3", low_digit},
    {"chain_4", low_digit},
    {"chain_5", high_digit},
    {"chain_6", high_digit},
    {"chain_7", low_digit},
    {"chain_8", low_digit},
    {"chain_9", high_digit},
}};

struct ChainBox {
    int parent = 0;
    int outline = 0;
    int fill = 0;
    int digit = 0;
};

struct Count {
    std::array<std::array<int, digits>, copies> clips{};
    float left = 0.0F;
    int shown = -1;
};

struct Line {
    int layer = 0;
    int parent = 0;
    int outline = 0;
    int fill = 0;
    int text = 0;
    float width = 0.0F;
    std::array<Count, near_timing::timings> counts{};
};

Line g_line;

std::optional<ChainBox> find_chain_box(int layer)
{
    const int digit = afp_clips::find(layer, chain_digit_clip);
    if (!afp_clips::valid(digit)) {
        return std::nullopt;
    }
    const std::optional<int> parent = afp_clips::parent(digit);
    if (!parent) {
        return std::nullopt;
    }
    std::vector<int> outlines;
    std::vector<int> fills;
    for (const int child : afp_objects::timeline_children(*parent)) {
        const std::optional<int> shape = afp_objects::character_of(child);
        if (shape == character::frame_outline) {
            outlines.push_back(child);
        } else if (shape == character::frame_fill) {
            fills.push_back(child);
        }
    }
    if (outlines.size() != frames || fills.size() != frames) {
        return std::nullopt;
    }
    return ChainBox{.parent = *parent, .outline = outlines[chain_frame], .fill = fills[chain_frame], .digit = digit};
}

int copy_of(int parent, const char* name, int depth, int source)
{
    const int copy = afp_clips::create(parent, name, depth);
    return afp_clips::valid(copy) && afp_objects::show_character_of(copy, source) ? copy : 0;
}

float add_word(int text, std::size_t timing, float x)
{
    const int word = afp_clips::create(text, word_names[timing], static_cast<int>(timing));
    afp_clips::set_color(word, fast_slow_style::tinted(fast_slow_style::labels[timing].tone));
    for (std::size_t i = 0; i < letters; ++i) {
        const Letter& letter = words[timing][i];
        const int clip = afp_clips::create(word, letter_names[i], static_cast<int>(i));
        afp_clips::show_bitmap(clip, letter.bitmap);
        afp_clips::set_matrix(clip,
            letter.look == Look::upside_down ? glyph_line::upside_down(letter.ink, letter_cell, x)
                                             : glyph_line::upright(letter.ink, letter_cell, x));
        if (letter.look == Look::painted_white) {
            afp_clips::set_color(clip, fast_slow_style::painted(white, 1.0F));
        }
        x += letter_pitch;
    }
    return x;
}

float add_digits(int text, std::size_t copy, std::size_t timing, float x)
{
    Count& count = g_line.counts[timing];
    const std::size_t first_depth = near_timing::timings + timing * digits;
    for (std::size_t i = 0; i < digits; ++i) {
        count.clips[copy][i] = afp_clips::create(text, digit_names[timing][i], static_cast<int>(first_depth + i));
    }
    count.left = x;
    return x + digit_pitch * static_cast<float>(digits);
}

float add_copy(std::size_t copy)
{
    const int clip = afp_clips::create(g_line.text, copy_names[copy], static_cast<int>(copy));
    afp_clips::set_position(clip, copy_offsets[copy][0], copy_offsets[copy][1]);
    afp_clips::set_color(clip, copy_share);
    afp_clips::set_additive(clip);
    float x = 0.0F;
    for (std::size_t timing = 0; timing < near_timing::timings; ++timing) {
        x = add_word(clip, timing, x) + label_gap;
        x = add_digits(clip, copy, timing, x) + count_gap;
    }
    return x - count_gap;
}

bool build(int layer, const ChainBox& chain)
{
    g_line = Line{.parent = chain.parent};
    int depth = 1;
    g_line.outline = copy_of(chain.parent, "dilemma_fast_slow_outline", depth++, chain.outline);
    g_line.fill = copy_of(chain.parent, "dilemma_fast_slow_fill", depth++, chain.fill);
    g_line.text = afp_clips::create(chain.parent, "dilemma_fast_slow", depth);
    if (!afp_clips::valid(g_line.outline) || !afp_clips::valid(g_line.fill) || !afp_clips::valid(g_line.text)) {
        return false;
    }
    for (std::size_t copy = 0; copy < copies; ++copy) {
        g_line.width = add_copy(copy);
    }
    g_line.layer = layer;
    return true;
}

bool built_for(int layer, const ChainBox& chain)
{
    return g_line.layer == layer && g_line.parent == chain.parent && afp_clips::valid(g_line.outline)
        && afp_clips::valid(g_line.fill) && afp_clips::valid(g_line.text);
}

void place_shape(int copy, int original, const afp_math::Matrix& squash)
{
    const std::array<float, 2> anchor = afp_clips::anchor_of(original);
    afp_clips::set_matrix(copy,
        afp_math::multiply(
            squash, afp_math::multiply(afp_clips::matrix_of(original), afp_math::translation(-anchor[0], -anchor[1]))));
    afp_clips::set_color(copy, afp_clips::color_of(original));
    afp_clips::set_visible(copy, true);
}

void place(const ChainBox& chain)
{
    using namespace afp_math::matrix_index;
    const afp_math::Matrix box = afp_clips::matrix_of(chain.outline);
    const float half_height = afp_clips::anchor_of(chain.outline)[1] * box[d];
    const float centre = box[ty] + half_height + box_gap + half_height * box_squash;
    const afp_math::Matrix squash{1.0F, 0.0F, 0.0F, box_squash, 0.0F, centre - box[ty] * box_squash};
    place_shape(g_line.outline, chain.outline, squash);
    place_shape(g_line.fill, chain.fill, squash);
    afp_clips::set_position(
        g_line.text, std::round(box[tx] - g_line.width * units::half), std::round(centre - text_height * units::half));
    afp_clips::set_color(g_line.text, afp_clips::color_of(chain.digit));
    afp_clips::set_visible(g_line.text, true);
}

void show_digit(const Count& count, std::size_t place, int value)
{
    const Digit& digit = digit_shapes[static_cast<std::size_t>(value)];
    const afp_math::Matrix matrix
        = glyph_line::upright(digit.ink, digit_cell, count.left + digit_pitch * static_cast<float>(place));
    for (const std::array<int, digits>& copy : count.clips) {
        afp_clips::show_bitmap(copy[place], digit.bitmap);
        afp_clips::set_matrix(copy[place], matrix);
    }
}

void show_counts()
{
    for (std::size_t timing = 0; timing < near_timing::timings; ++timing) {
        Count& count = g_line.counts[timing];
        const int value = std::min(near_timing::counts()[timing], max_count);
        if (value == count.shown) {
            continue;
        }
        count.shown = value;
        int rest = value;
        for (std::size_t place = digits; place-- > 0;) {
            show_digit(count, place, rest % units::decimal_base);
            rest /= units::decimal_base;
        }
    }
}

}

void update(std::uintptr_t counts_panel)
{
    const int layer = layout::BM2DLayer::afp_layer.get(counts_panel);
    const std::optional<ChainBox> chain = find_chain_box(layer);
    if (!chain) {
        hide(counts_panel);
        return;
    }
    if (!built_for(layer, *chain) && !build(layer, *chain)) {
        return;
    }
    place(*chain);
    show_counts();
}

void hide(std::uintptr_t counts_panel)
{
    if (g_line.layer != layout::BM2DLayer::afp_layer.get(counts_panel)) {
        return;
    }
    for (const int clip : {g_line.outline, g_line.fill, g_line.text}) {
        if (afp_clips::valid(clip)) {
            afp_clips::set_visible(clip, false);
        }
    }
}

}
