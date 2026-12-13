#include "games/infinite_infection/result_rows.h"
#include "core/units.h"
#include "hook/game_module.h"

#include "core/afp_math.h"
#include "features/afp_clips.h"
#include "features/fast_slow_style.h"
#include "features/near_timing.h"
#include "games/infinite_infection/afp_layout.h"
#include "games/infinite_infection/afp_objects.h"
#include "games/infinite_infection/game_layout.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <optional>
#include <vector>

namespace dilemma::infinite_infection::result_rows {

namespace {

using ImageInfoFn = int(__cdecl*)(void* info, const char* name);

namespace character {
constexpr int frame_outline = 293;
constexpr int frame_fill = 290;
constexpr int detail_text = 211;
constexpr int maximum_chain_text = 208;
constexpr int count_row_outline = 287;
constexpr int count_row_fill = 284;
}

constexpr std::size_t count_row_total = 3;
constexpr std::size_t error_row = 2;

constexpr std::array<const char*, 4> chain_digit_clips{"chain_1_usr", "chain_2_usr", "chain_3_usr", "chain_4_usr"};
constexpr const char* near_row_clip = "near_1_usr";
constexpr const char* error_row_clip = "error_1_usr";
constexpr std::array<const char*, 10> chain_bitmaps{
    "chain_0", "chain_1", "chain_2", "chain_3", "chain_4", "chain_5", "chain_6", "chain_7", "chain_8", "chain_9"};
constexpr std::array<const char*, near_timing::timings> row_names{"fast", "slow"};
constexpr std::array<const char*, near_timing::timings> initials{"haitei_p_f", "score_text_s"};
constexpr fast_slow_style::Tone white{1.0F, 1.0F, 1.0F};
constexpr std::array<const char*, 4> digit_names{"thousands", "hundreds", "tens", "ones"};
constexpr int digits = 4;
constexpr int max_count = 9999;
constexpr float label_gap = 3.0F;

struct Size {
    float width;
    float height;
};

struct Originals {
    std::array<int, 2> outlines{};
    std::array<int, 2> fills{};
    int detail_text = 0;
    int maximum_chain_text = 0;
    std::array<int, count_row_total> count_rows{};
    std::array<int, count_row_total> count_row_fills{};
    std::array<int, digits> chain_digits{};
    int near_row = 0;
    int error_row = 0;
};

struct Shift {
    float x;
    float y;
};

struct Row {
    int clip = 0;
    float letter_width = 0.0F;
    std::array<int, digits> digits{};
    int shown = -1;
};

struct ChainDigits {
    float left;
    float right;
    float top;
    float pitch;
    float scale;
};

struct Clones {
    int layer = 0;
    int parent = 0;
    std::array<int, 2> detail_frame{};
    int detail_text = 0;
    int maximum_chain_text = 0;
    std::array<int, 2> chain_frame{};
    std::array<int, digits> chain_digits{};
    std::array<int, digits> chain_shown{-1, -1, -1, -1};
    std::array<int, 2> our_frame{};
    int text = 0;
    std::array<Row, near_timing::timings> rows{};
    float laid_out_pitch = 0.0F;
    float digit_height = 0.0F;
};

ImageInfoFn g_image_info = nullptr;
Clones g_clones;

std::optional<Size> image_size(const char* name)
{
    std::array<std::uint8_t, afp_layout::image_info::size> info{};
    if (g_image_info(info.data(), name) != 0) {
        return std::nullopt;
    }
    const std::uintptr_t address = address_of(info.data());
    return Size{static_cast<float>(afp_layout::image_info::width.get(address)),
        static_cast<float>(afp_layout::image_info::height.get(address))};
}

struct PanelChildren {
    std::vector<int> outlines;
    std::vector<int> fills;
    std::vector<int> detail_texts;
    std::vector<int> maximum_chain_texts;
    std::vector<int> count_rows;
    std::vector<int> count_row_fills;
};

std::vector<int>* children_of_character(PanelChildren& children, int character)
{
    switch (character) {
    case character::frame_outline:
        return &children.outlines;
    case character::frame_fill:
        return &children.fills;
    case character::detail_text:
        return &children.detail_texts;
    case character::maximum_chain_text:
        return &children.maximum_chain_texts;
    case character::count_row_outline:
        return &children.count_rows;
    case character::count_row_fill:
        return &children.count_row_fills;
    default:
        return nullptr;
    }
}

PanelChildren panel_children(int parent)
{
    PanelChildren children;
    for (const int child : afp_objects::timeline_children(parent)) {
        if (std::vector<int>* group = children_of_character(children, afp_objects::character_of(child).value_or(-1))) {
            group->push_back(child);
        }
    }
    return children;
}

bool complete(const PanelChildren& children)
{
    return children.outlines.size() == 2 && children.fills.size() == 2 && children.detail_texts.size() == 1
        && children.maximum_chain_texts.size() == 1 && children.count_rows.size() == count_row_total
        && children.count_row_fills.size() == count_row_total;
}

bool find_chain_digits(int layer, Originals& originals)
{
    for (std::size_t i = 0; i < chain_digit_clips.size(); ++i) {
        originals.chain_digits[i] = afp_clips::find(layer, chain_digit_clips[i]);
        if (!afp_clips::valid(originals.chain_digits[i])) {
            return false;
        }
    }
    return true;
}

std::optional<Originals> find_originals(int layer)
{
    Originals originals;
    if (!find_chain_digits(layer, originals)) {
        return std::nullopt;
    }
    originals.near_row = afp_clips::find(layer, near_row_clip);
    originals.error_row = afp_clips::find(layer, error_row_clip);
    const std::optional<int> parent = afp_clips::parent(originals.chain_digits[0]);
    if (!afp_clips::valid(originals.near_row) || !afp_clips::valid(originals.error_row) || !parent) {
        return std::nullopt;
    }
    const PanelChildren children = panel_children(*parent);
    if (!complete(children)) {
        return std::nullopt;
    }
    std::ranges::copy(children.count_rows, originals.count_rows.begin());
    std::ranges::copy(children.count_row_fills, originals.count_row_fills.begin());
    std::ranges::copy(children.outlines, originals.outlines.begin());
    std::ranges::copy(children.fills, originals.fills.begin());
    originals.detail_text = children.detail_texts[0];
    originals.maximum_chain_text = children.maximum_chain_texts[0];
    return originals;
}

int shape_clone(int parent, const char* name, int depth, int source)
{
    const int clone = afp_clips::create(parent, name, depth);
    if (!afp_clips::valid(clone) || !afp_objects::show_character_of(clone, source)) {
        return 0;
    }
    return clone;
}

bool build_row(int text, std::size_t r, const Size& digit)
{
    const fast_slow_style::Label& label = fast_slow_style::labels[r];
    const std::optional<Size> letter = image_size(initials[r]);
    if (!letter || letter->height <= 0.0F) {
        return false;
    }
    Row& row = g_clones.rows[r];
    row.clip = afp_clips::create(text, row_names[r], static_cast<int>(r));
    afp_clips::set_color(row.clip, fast_slow_style::tinted(label.tone));
    const float letter_scale = digit.height / letter->height;
    const int initial = afp_clips::create(row.clip, "initial", 0);
    afp_clips::set_scale(initial, letter_scale);
    afp_clips::set_color(initial, fast_slow_style::painted(white, 1.0F));
    afp_clips::show_bitmap(initial, initials[r]);
    row.letter_width = letter->width * letter_scale;
    for (int d = 0; d < digits; ++d) {
        row.digits[static_cast<std::size_t>(d)] = afp_clips::create(row.clip, digit_names[d], 1 + d);
    }
    row.shown = -1;
    return true;
}

bool build_text(int parent, int depth)
{
    const std::optional<Size> digit = image_size(chain_bitmaps[0]);
    const int text = afp_clips::create(parent, "dilemma_fast_slow", depth);
    if (!digit || digit->height <= 0.0F || !afp_clips::valid(text)) {
        return false;
    }
    for (std::size_t r = 0; r < near_timing::timings; ++r) {
        if (!build_row(text, r, *digit)) {
            return false;
        }
    }
    g_clones.text = text;
    g_clones.laid_out_pitch = 0.0F;
    g_clones.digit_height = digit->height;
    return true;
}

bool build(int layer, const Originals& originals)
{
    const std::optional<int> parent = afp_clips::parent(originals.chain_digits[0]);
    if (!parent) {
        return false;
    }
    int depth = 1;
    g_clones.detail_frame = {shape_clone(*parent, "dilemma_detail_outline", depth++, originals.outlines[0]),
        shape_clone(*parent, "dilemma_detail_fill", depth++, originals.fills[0])};
    g_clones.detail_text = shape_clone(*parent, "dilemma_detail_text", depth++, originals.detail_text);
    g_clones.maximum_chain_text
        = shape_clone(*parent, "dilemma_maximum_chain_text", depth++, originals.maximum_chain_text);
    g_clones.chain_frame = {shape_clone(*parent, "dilemma_chain_outline", depth++, originals.outlines[1]),
        shape_clone(*parent, "dilemma_chain_fill", depth++, originals.fills[1])};
    for (std::size_t i = 0; i < chain_digit_clips.size(); ++i) {
        g_clones.chain_digits[i] = afp_clips::create(*parent, digit_names[i], depth++);
    }
    g_clones.chain_shown = {-1, -1, -1, -1};
    g_clones.our_frame = {shape_clone(*parent, "dilemma_fast_slow_outline", depth++, originals.count_rows[error_row]),
        shape_clone(*parent, "dilemma_fast_slow_fill", depth++, originals.count_row_fills[error_row])};
    if (!build_text(*parent, depth)) {
        return false;
    }
    g_clones.parent = *parent;
    g_clones.layer = layer;
    return true;
}

bool built()
{
    const auto valid = [](int clip) { return afp_clips::valid(clip); };
    return std::ranges::all_of(g_clones.detail_frame, valid) && valid(g_clones.detail_text)
        && valid(g_clones.maximum_chain_text) && std::ranges::all_of(g_clones.chain_frame, valid)
        && std::ranges::all_of(g_clones.chain_digits, valid) && std::ranges::all_of(g_clones.our_frame, valid)
        && valid(g_clones.text);
}

float row_y(int clip)
{
    return afp_clips::matrix_of(clip)[afp_math::matrix_index::ty];
}

afp_math::Matrix placed_at(int original, Shift shift)
{
    const std::array<float, 2> anchor = afp_clips::anchor_of(original);
    return afp_math::multiply(afp_math::translation(shift.x, shift.y),
        afp_math::multiply(afp_clips::matrix_of(original), afp_math::translation(-anchor[0], -anchor[1])));
}

void place(int clone, int original, Shift shift)
{
    afp_clips::set_matrix(clone, placed_at(original, shift));
    afp_clips::set_color(clone, afp_clips::color_of(original));
    afp_clips::set_visible(clone, true);
}

void move(int clone, int original, Shift shift)
{
    place(clone, original, shift);
    afp_clips::set_visible(original, false);
}

float left_edge_of(int centred)
{
    return afp_clips::matrix_of(centred)[4] - afp_clips::anchor_of(centred)[0] * afp_clips::matrix_of(centred)[0];
}

float right_edge_of(int centred)
{
    return afp_clips::matrix_of(centred)[4] + afp_clips::anchor_of(centred)[0] * afp_clips::matrix_of(centred)[0];
}

float column_shift(const Originals& originals)
{
    const float row_pitch = row_y(originals.error_row) - row_y(originals.near_row);
    const float gap = row_pitch - 2.0F * afp_clips::anchor_of(originals.outlines[1])[1];
    float nearest = left_edge_of(originals.count_rows[0]);
    for (const int row : originals.count_rows) {
        nearest = std::min(nearest, left_edge_of(row));
    }
    return std::min(0.0F, nearest - gap - right_edge_of(originals.outlines[1]));
}

void show_chain_digits(const Originals& originals, Shift shift)
{
    int rest = std::min(layout::globals::result_chain_count.get(), max_count);
    for (int d = digits - 1; d >= 0; --d) {
        const auto i = static_cast<std::size_t>(d);
        const int digit = rest % units::decimal_base;
        if (g_clones.chain_shown[i] != digit) {
            g_clones.chain_shown[i] = digit;
            afp_clips::show_bitmap(g_clones.chain_digits[i], chain_bitmaps[static_cast<std::size_t>(digit)]);
        }
        move(g_clones.chain_digits[i], originals.chain_digits[i], shift);
        rest /= units::decimal_base;
    }
}

void show_counts()
{
    for (std::size_t r = 0; r < near_timing::timings; ++r) {
        Row& row = g_clones.rows[r];
        const int value = std::min(near_timing::counts()[r], max_count);
        if (value == row.shown) {
            continue;
        }
        row.shown = value;
        int rest = value;
        for (int d = digits - 1; d >= 0; --d) {
            afp_clips::show_bitmap(row.digits[static_cast<std::size_t>(d)],
                chain_bitmaps[static_cast<std::size_t>(rest % units::decimal_base)]);
            rest /= units::decimal_base;
        }
    }
}

ChainDigits chain_digits_of(const Originals& originals)
{
    const afp_math::Matrix first = placed_at(originals.chain_digits[0], {0.0F, 0.0F});
    const afp_math::Matrix last = placed_at(originals.chain_digits[digits - 1], {0.0F, 0.0F});
    using namespace afp_math::matrix_index;
    const float pitch = (last[tx] - first[tx]) / static_cast<float>(digits - 1);
    return {first[tx], last[tx] + pitch, first[ty], pitch, first[a]};
}

float row_width(const Row& row, float local_pitch)
{
    return row.letter_width + label_gap + local_pitch * static_cast<float>(digits);
}

void place_row(const Row& row, float left, float local_pitch)
{
    afp_clips::set_position(row.clip, left, 0.0F);
    for (int d = 0; d < digits; ++d) {
        afp_clips::set_position(row.digits[static_cast<std::size_t>(d)],
            row.letter_width + label_gap + local_pitch * static_cast<float>(d), 0.0F);
    }
}

float lay_out_text(float local_pitch)
{
    float left = 0.0F;
    for (const Row& row : g_clones.rows) {
        if (local_pitch != g_clones.laid_out_pitch) {
            place_row(row, left, local_pitch);
        }
        left += row_width(row, local_pitch) + local_pitch;
    }
    g_clones.laid_out_pitch = local_pitch;
    return left - local_pitch;
}

void place_ours(const Originals& originals, Shift shift)
{
    const ChainDigits chain = chain_digits_of(originals);
    if (chain.scale <= 0.0F || chain.pitch <= 0.0F) {
        return;
    }
    const float local_pitch = chain.pitch / chain.scale;
    const float text_width = lay_out_text(local_pitch) * chain.scale;
    const float left_edge = left_edge_of(originals.outlines[1]);
    const float right_edge = right_edge_of(originals.outlines[1]);
    const float padding = (chain.left - left_edge) + (right_edge - chain.right);
    const int error_box = originals.count_rows[error_row];
    const float box_width = right_edge_of(error_box) - left_edge_of(error_box);
    const float fit = std::min(1.0F, (box_width - padding) / text_width);
    const Shift box_shift{right_edge + shift.x - right_edge_of(error_box),
        afp_clips::matrix_of(originals.outlines[1])[afp_math::matrix_index::ty] + shift.y
            - afp_clips::matrix_of(error_box)[afp_math::matrix_index::ty]};
    place(g_clones.our_frame[0], error_box, box_shift);
    place(g_clones.our_frame[1], originals.count_row_fills[error_row], box_shift);
    const float scale = chain.scale * fit;
    const float centre_x = afp_clips::matrix_of(error_box)[afp_math::matrix_index::tx] + box_shift.x;
    afp_clips::set_matrix(g_clones.text,
        {scale, 0.0F, 0.0F, scale, centre_x - text_width * fit * units::half,
            chain.top + shift.y + g_clones.digit_height * (chain.scale - scale) * units::half});
    afp_clips::set_color(g_clones.text, afp_clips::color_of(error_box));
    afp_clips::set_visible(g_clones.text, true);
}

void hide()
{
    if (g_clones.layer == 0 || !built()) {
        return;
    }
    for (const int clip : {g_clones.detail_frame[0], g_clones.detail_frame[1], g_clones.detail_text,
             g_clones.maximum_chain_text, g_clones.chain_frame[0], g_clones.chain_frame[1], g_clones.our_frame[0],
             g_clones.our_frame[1], g_clones.text}) {
        afp_clips::set_visible(clip, false);
    }
    for (const int clip : g_clones.chain_digits) {
        afp_clips::set_visible(clip, false);
    }
}

}

bool install(HMODULE afputils)
{
    g_image_info = game::export_of<ImageInfoFn>(afputils, "afpu_get_image_info");
    return g_image_info != nullptr;
}

void update(std::uintptr_t counts_panel)
{
    const int layer = layout::BM2DLayer::afp_layer.get(counts_panel);
    const std::optional<Originals> originals = find_originals(layer);
    if (!originals) {
        hide();
        return;
    }
    const std::optional<int> parent = afp_clips::parent(originals->chain_digits[0]);
    if ((g_clones.layer != layer || g_clones.parent != parent || !built()) && !build(layer, *originals)) {
        g_clones.layer = 0;
        return;
    }
    const float column = column_shift(*originals);
    const float row_shift = row_y(originals->near_row) - row_y(originals->chain_digits[0]);
    const Shift moved{column, row_shift};
    const Shift ours{column, row_shift + row_y(originals->error_row) - row_y(originals->near_row)};
    move(g_clones.detail_frame[0], originals->outlines[0], moved);
    move(g_clones.detail_frame[1], originals->fills[0], moved);
    move(g_clones.detail_text, originals->detail_text, moved);
    move(g_clones.maximum_chain_text, originals->maximum_chain_text, moved);
    move(g_clones.chain_frame[0], originals->outlines[1], moved);
    move(g_clones.chain_frame[1], originals->fills[1], moved);
    show_chain_digits(*originals, moved);
    place_ours(*originals, ours);
    show_counts();
}

void restore(std::uintptr_t counts_panel)
{
    const int layer = layout::BM2DLayer::afp_layer.get(counts_panel);
    if (g_clones.layer != layer || !built()) {
        return;
    }
    if (const std::optional<Originals> originals = find_originals(layer)) {
        for (const int clip : {originals->outlines[0], originals->outlines[1], originals->fills[0], originals->fills[1],
                 originals->detail_text, originals->maximum_chain_text}) {
            afp_clips::set_visible(clip, true);
        }
        for (const int clip : originals->chain_digits) {
            afp_clips::set_visible(clip, true);
        }
    }
    hide();
}

}
