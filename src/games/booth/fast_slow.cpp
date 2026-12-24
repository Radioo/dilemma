#include "games/booth/fast_slow.h"
#include "core/units.h"

#include "core/afp_math.h"
#include "core/cut_rects.h"
#include "features/afp_clips.h"
#include "features/fast_slow_indicator.h"
#include "features/fast_slow_style.h"
#include "features/near_timing.h"
#include "games/booth/afp_layout.h"
#include "games/booth/afp_objects.h"
#include "games/booth/game_layout.h"
#include "hook/game_module.h"

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

namespace dilemma::booth::fast_slow {

namespace {

constexpr CodeSite bitmap_info{0x96FA0, {0x8B, 0x44, 0x24, 0x20, 0x8B}};
constexpr CodeSite game_work_reset{0x559D0, {0x53, 0x56, 0x57, 0x8B, 0x79}};
constexpr CodeSite near_judged{0x52FEE, {0x8B, 0x86, 0xB4, 0x3B, 0x00}};
constexpr CodeSite critical_judged{0x52F46, {0x8B, 0x43, 0x1C, 0xE8, 0xC2}};
constexpr CodeSite result_counts_shown{0x613AA, {0xA1, 0x1C, 0x54, 0x0F, 0x10}};
constexpr game::Global<std::int32_t> result_near_count{0xF5418};

namespace cGameGeoTex {
constexpr Field<std::array<std::int32_t, 4>> lane_offset{0x3BC4};
}

namespace CResultDisplay {
constexpr Field<std::uintptr_t> panel{0x14};
}

namespace result_panel {
constexpr const char* frame_bitmap = "frame";
constexpr std::array<int, 1> frame_path{3};
constexpr const char* glow_bitmap = "frame_light";
constexpr std::array<int, 3> glow_path{4, 2, 2};
constexpr int copied_from_row = 566;
constexpr int divider_row = 580;
constexpr std::array<float, 2> label_centres{155.0F, 347.0F};
constexpr int gap_top = 574;
constexpr int gap_rows = 12;
constexpr int fill_top = 583;
constexpr int gap_padding = 4;
constexpr CutRect glow_text_block{330, 566, 92, 18};
}

namespace glyph {
constexpr float letter_cell = 14.0F;
constexpr float letter_top = 2.0F;
constexpr float letter_height = 17.0F;
constexpr float digit_pitch = 16.0F;
constexpr float digit_top = 1.0F;
constexpr float digit_height = 15.0F;
}

struct Row {
    const char* name;
    std::array<const char*, units::decimal_base> digits;
};

constexpr std::array<Row, near_timing::timings> rows{
    Row{"fast", {"rp_0", "rp_1", "rp_2", "rp_3", "rp_4", "rp_5", "rp_6", "rp_7", "rp_8", "rp_9"}},
    Row{"slow", {"pc_0", "pc_1", "pc_2", "pc_3", "pc_4", "pc_5", "pc_6", "pc_7", "pc_8", "pc_9"}},
};

constexpr fast_slow_indicator::Placement song_placement{
    .anchor_clip = "usr_speed_0",
    .centre_x = 360.0F,
    .text_top = 666.0F,
    .letter_pitch = glyph::letter_cell,
    .letter_top = glyph::letter_top,
};

constexpr std::array<const char*, 4> letter_names{"l0", "l1", "l2", "l3"};
constexpr std::array<const char*, 4> digit_names{"thousands", "hundreds", "tens", "ones"};
constexpr int digits = 4;
constexpr int max_count = 9999;
constexpr float text_height = 10.0F;
constexpr float label_gap = 4.0F;
constexpr int copies_depth = 1;
constexpr int block_depth = 2;

struct Size {
    int width;
    int height;
};

struct Copy {
    const char* bitmap;
    std::span<const int> path;
    Size size{};
    int clip = 0;
    std::uintptr_t masked = 0;
};

struct Shown {
    std::uintptr_t panel = 0;
    std::uintptr_t panel_clip = 0;
    int block = 0;
    std::array<Copy, 2> copies{Copy{result_panel::frame_bitmap, result_panel::frame_path},
        Copy{result_panel::glow_bitmap, result_panel::glow_path}};
    std::array<std::array<int, digits>, rows.size()> digits{};
    std::array<int, rows.size()> values{-1, -1};
};

safetyhook::InlineHook g_reset_hook;
safetyhook::MidHook g_near_hook;
safetyhook::MidHook g_critical_hook;
safetyhook::MidHook g_result_hook;
Shown g_shown;

int __fastcall hooked_game_work_reset(std::uintptr_t work, void*, std::uintptr_t settings)
{
    near_timing::reset();
    return g_reset_hook.thiscall<int>(work, settings);
}

void on_near_judged(safetyhook::Context& ctx)
{
    near_timing::record(cGameGeoTex::lane_offset.get(ctx.esi)[ctx.edi]);
}

void on_critical_judged(safetyhook::Context& ctx)
{
    near_timing::record_critical(static_cast<std::int32_t>(ctx.ecx));
}

std::uintptr_t child_at_depth(std::uintptr_t clip, int depth)
{
    if (clip == 0) {
        return 0;
    }
    for (std::uintptr_t child = afp_layout::object::first_child.get(clip); child != 0;
        child = afp_layout::object::next.get(child)) {
        if (afp_layout::object::depth.get(child) == depth) {
            return child;
        }
    }
    return 0;
}

std::optional<Size> bitmap_size(const char* name)
{
    std::uint32_t id = 0;
    int texture_width = 0;
    int texture_height = 0;
    float u0 = 0.0F;
    float u1 = 0.0F;
    float v0 = 0.0F;
    float v1 = 0.0F;
    if (!layout::functions::bitmap_info.get()(&id, &texture_width, &texture_height, &u0, &u1, &v0, &v1, name)) {
        return std::nullopt;
    }
    return Size{static_cast<int>(std::lround((u1 - u0) * static_cast<float>(texture_width))),
        static_cast<int>(std::lround((v1 - v0) * static_cast<float>(texture_height)))};
}

struct Placement {
    std::uintptr_t object = 0;
    afp_math::Matrix matrix = afp_math::identity;
    afp_clips::Color color = afp_math::no_tint;
    bool visible = true;
};

std::optional<Placement> follow(std::uintptr_t panel_clip, std::span<const int> path)
{
    Placement placement;
    std::uintptr_t object = panel_clip;
    for (const int depth : path) {
        object = child_at_depth(object, depth);
        if (object == 0 || afp_layout::object::matrix3d.get(object) != 0) {
            return std::nullopt;
        }
        placement.matrix = afp_math::multiply(placement.matrix, afp_objects::local_matrix(object));
        placement.color = afp_math::compose(placement.color, afp_objects::color_of(object));
        placement.visible = placement.visible && afp_objects::is_shown(object);
    }
    if (afp_layout::object::first_child.get(object) != 0) {
        return std::nullopt;
    }
    placement.object = object;
    return placement;
}

struct Patch {
    CutRect source;
    float shift_down;
};

struct CopySource {
    const char* bitmap;
    int depth;
    Size size;
};

int make_copy(int parent, const CopySource& source, std::span<const CutRect> holes, std::span<const Patch> patches)
{
    const auto [bitmap, depth, size] = source;
    const std::string name = std::string("dilemma_") + bitmap;
    const int copy = afp_clips::create(parent, name.c_str(), depth);
    const std::vector<CutRect> pieces = rects_around(size.width, size.height, holes);
    int piece_depth = 0;
    const auto add_piece = [&](const CutRect& area, float shift_down) {
        const std::string piece_name = "piece" + std::to_string(piece_depth);
        const int piece = afp_clips::create(copy, piece_name.c_str(), piece_depth++);
        afp_clips::show_bitmap(piece, bitmap);
        afp_clips::set_mask(piece, area);
        afp_clips::set_position(piece, 0.0F, shift_down);
    };
    for (const CutRect& piece : pieces) {
        add_piece(piece, 0.0F);
    }
    for (const Patch& patch : patches) {
        add_piece(patch.source, patch.shift_down);
    }
    afp_clips::set_visible(copy, false);
    return copy;
}

void refresh(Copy& copy)
{
    const std::optional<Placement> placement = follow(g_shown.panel_clip, copy.path);
    if (!placement) {
        afp_clips::set_visible(copy.clip, false);
        return;
    }
    if (placement->object != copy.masked) {
        const auto anchor = afp_layout::object::anchor.get(placement->object);
        afp_clips::set_mask(afp_objects::clip_of(placement->object),
            {static_cast<int>(-anchor[0]), static_cast<int>(-anchor[1]), copy.size.width,
                result_panel::copied_from_row});
        copy.masked = placement->object;
    }
    afp_clips::set_matrix(copy.clip, placement->matrix);
    afp_clips::set_color(copy.clip, placement->color);
    afp_clips::set_visible(copy.clip, placement->visible);
}

struct TextLayout {
    float letter_scale;
    float digit_scale;
    float label_width;
    float digit_pitch;
    float text_width;
    float text_top;
};

struct FrameCuts {
    std::array<CutRect, 1 + rows.size()> holes;
    std::array<Patch, rows.size()> line_fills;
};

TextLayout text_layout()
{
    const float letter_scale = text_height / glyph::letter_height;
    const float digit_scale = text_height / glyph::digit_height;
    const float label_width = glyph::letter_cell * letter_scale * static_cast<float>(letter_names.size());
    const float digit_pitch = glyph::digit_pitch * digit_scale;
    return {letter_scale, digit_scale, label_width, digit_pitch,
        label_width + label_gap + digit_pitch * static_cast<float>(digits),
        static_cast<float>(result_panel::divider_row) - text_height * units::half};
}

float row_left(std::size_t r, const TextLayout& text)
{
    return result_panel::label_centres[r] - text.text_width * units::half;
}

void add_letters(int row, const fast_slow_style::Label& label, const TextLayout& text)
{
    for (std::size_t i = 0; i < label.letters.size(); ++i) {
        const int letter = afp_clips::create(row, letter_names[i], static_cast<int>(i));
        afp_clips::set_position(letter, glyph::letter_cell * text.letter_scale * static_cast<float>(i),
            -glyph::letter_top * text.letter_scale);
        afp_clips::set_scale(letter, text.letter_scale);
        afp_clips::show_bitmap(letter, label.letters[i]);
    }
}

void add_digits(int row, std::size_t r, const TextLayout& text)
{
    for (int d = 0; d < digits; ++d) {
        const int digit = afp_clips::create(row, digit_names[d], digits + d);
        afp_clips::set_position(digit, text.label_width + label_gap + text.digit_pitch * static_cast<float>(d),
            -glyph::digit_top * text.digit_scale);
        afp_clips::set_scale(digit, text.digit_scale);
        g_shown.digits[r][d] = digit;
    }
}

void add_row(int block, std::size_t r, const TextLayout& text)
{
    const fast_slow_style::Label& label = fast_slow_style::labels[r];
    const int row = afp_clips::create(block, rows[r].name, static_cast<int>(r));
    afp_clips::set_position(row, row_left(r, text), text.text_top);
    afp_clips::set_color(row, fast_slow_style::painted(label.tone, 1.0F));
    add_letters(row, label, text);
    add_digits(row, r, text);
}

FrameCuts frame_cuts(int frame_width, const TextLayout& text)
{
    FrameCuts cuts{};
    cuts.holes[0] = CutRect{0, 0, frame_width, result_panel::copied_from_row};
    for (std::size_t r = 0; r < rows.size(); ++r) {
        const int gap_left = static_cast<int>(row_left(r, text)) - result_panel::gap_padding;
        const int gap_width = static_cast<int>(text.text_width) + 2 * result_panel::gap_padding + 1;
        cuts.holes[1 + r] = {gap_left, result_panel::gap_top, gap_width, result_panel::gap_rows};
        cuts.line_fills[r] = {{gap_left, result_panel::fill_top, gap_width, result_panel::gap_rows},
            static_cast<float>(result_panel::gap_top - result_panel::fill_top)};
    }
    return cuts;
}

struct CopySizes {
    Size frame;
    Size glow;
};

void make_copies(int copies, CopySizes sizes, const FrameCuts& cuts)
{
    const std::array<CutRect, 2> glow_holes{
        CutRect{0, 0, sizes.glow.width, result_panel::copied_from_row}, result_panel::glow_text_block};
    Copy& frame_copy = g_shown.copies[0];
    Copy& glow_copy = g_shown.copies[1];
    frame_copy.size = sizes.frame;
    frame_copy.clip = make_copy(copies, {result_panel::frame_bitmap, 0, sizes.frame}, cuts.holes, cuts.line_fills);
    frame_copy.masked = 0;
    glow_copy.size = sizes.glow;
    glow_copy.clip = make_copy(copies, {result_panel::glow_bitmap, 1, sizes.glow}, glow_holes, {});
    glow_copy.masked = 0;
}

void remember_shown(std::uintptr_t panel, std::uintptr_t panel_clip, int block)
{
    g_shown.panel = panel;
    g_shown.panel_clip = panel_clip;
    g_shown.block = block;
    g_shown.values = {-1, -1};
}

bool build(std::uintptr_t panel)
{
    const int afp_layer = layout::BM2DLayer::afp_layer.get(panel);
    const int ones = afp_clips::find(afp_layer, "near_0_usr");
    if (!afp_clips::valid(ones)) {
        return false;
    }
    const std::uintptr_t panel_clip = afp_layout::object::parent.get(afp_objects::object_of(ones));
    const std::optional<Placement> frame = follow(panel_clip, result_panel::frame_path);
    const std::optional<Size> frame_size = bitmap_size(result_panel::frame_bitmap);
    const std::optional<Size> glow_size = bitmap_size(result_panel::glow_bitmap);
    if (!frame || !frame_size || !glow_size) {
        return false;
    }
    const int parent = afp_objects::clip_of(panel_clip);
    const int copies = afp_clips::create(parent, "dilemma_frame_copies", copies_depth);
    const int block = afp_clips::create(parent, "dilemma_fast_slow", block_depth);
    if (!afp_clips::valid(copies) || !afp_clips::valid(block)) {
        return false;
    }
    afp_clips::set_matrix(block, frame->matrix);
    const TextLayout text = text_layout();
    for (std::size_t r = 0; r < rows.size(); ++r) {
        add_row(block, r, text);
    }
    make_copies(copies, {*frame_size, *glow_size}, frame_cuts(frame_size->width, text));
    remember_shown(panel, panel_clip, block);
    return true;
}

void show_counts()
{
    for (std::size_t r = 0; r < rows.size(); ++r) {
        const int count = near_timing::counts()[r];
        const int value = count < max_count ? count : max_count;
        if (value == g_shown.values[r]) {
            continue;
        }
        g_shown.values[r] = value;
        int rest = value;
        for (int d = digits - 1; d >= 0; --d) {
            afp_clips::show_bitmap(g_shown.digits[r][d], rows[r].digits[rest % units::decimal_base]);
            rest /= units::decimal_base;
        }
    }
}

void on_result_counts_shown(safetyhook::Context& ctx)
{
    const std::uintptr_t panel = CResultDisplay::panel.get(ctx.esi);
    if (panel == 0 || near_timing::total() != result_near_count.get()) {
        return;
    }
    if ((g_shown.panel != panel || !afp_clips::valid(g_shown.block)) && !build(panel)) {
        return;
    }
    for (Copy& copy : g_shown.copies) {
        refresh(copy);
    }
    show_counts();
}

}

void show_latest_near(std::uintptr_t hud)
{
    const std::uintptr_t layer = layout::game_hud::song_panel.get(hud);
    if (layer == 0) {
        return;
    }
    fast_slow_indicator::update(layout::BM2DLayer::afp_layer.get(layer), song_placement);
}

bool install()
{
    if (!game::matches(bitmap_info) || !game::matches(game_work_reset) || !game::matches(near_judged)
        || !game::matches(critical_judged) || !game::matches(result_counts_shown)) {
        return false;
    }
    g_reset_hook = game::inline_hook_at(game_work_reset, &hooked_game_work_reset);
    g_near_hook = game::mid_hook_at(near_judged, on_near_judged);
    g_critical_hook = game::mid_hook_at(critical_judged, on_critical_judged);
    g_result_hook = game::mid_hook_at(result_counts_shown, on_result_counts_shown);
    return true;
}

}
