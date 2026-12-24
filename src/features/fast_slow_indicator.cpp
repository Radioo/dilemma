#include "features/fast_slow_indicator.h"

#include "core/millisecond_text.h"
#include "core/units.h"
#include "features/afp_clips.h"
#include "features/fast_slow_options.h"
#include "features/fast_slow_style.h"
#include "features/near_timing.h"

#include <array>
#include <chrono>
#include <cstddef>
#include <optional>
#include <span>

namespace dilemma::fast_slow_indicator {

namespace {

using near_timing::Judgement;

constexpr float alpha = 0xA0 / fast_slow_style::byte;
constexpr float dimmed = 0.85F;
constexpr std::chrono::milliseconds shown_for{750};
constexpr std::chrono::milliseconds blink_period{125};
constexpr std::chrono::milliseconds bright_part{62};
constexpr double judgement_ticks_per_second = 60.0;
constexpr float side_shift = 60.0F;
constexpr std::array<float, 5> place_shifts{0.0F, -326.0F, -176.0F, 152.0F, 0.0F};
constexpr std::array<const char*, millisecond_text::most_letters> letter_names{
    "l0", "l1", "l2", "l3", "l4", "l5", "l6", "l7", "l8"};

struct Line {
    const char* name;
    int depth;
    int clip = 0;
    std::array<int, letter_names.size()> letters{};
    std::optional<Judgement> shown;
};

struct Indicator {
    int layer = 0;
    Line words{.name = "dilemma_fast_slow", .depth = 2};
    Line milliseconds{.name = "dilemma_milliseconds", .depth = 3};
};

Indicator g_indicator;

bool build(Line& line, int root, const Placement& placement)
{
    line.clip = afp_clips::create(root, line.name, line.depth);
    line.shown.reset();
    if (!afp_clips::valid(line.clip)) {
        return false;
    }
    for (std::size_t i = 0; i < line.letters.size(); ++i) {
        line.letters[i] = afp_clips::create(line.clip, letter_names[i], static_cast<int>(i));
        afp_clips::set_position(line.letters[i], placement.letter_pitch * static_cast<float>(i), 0.0F);
    }
    afp_clips::set_visible(line.clip, false);
    return true;
}

bool build(int layer, const Placement& placement)
{
    const int anchor = afp_clips::find(layer, placement.anchor_clip);
    if (!afp_clips::valid(anchor)) {
        return false;
    }
    const int root = afp_clips::root(anchor);
    if (!build(g_indicator.words, root, placement) || !build(g_indicator.milliseconds, root, placement)) {
        return false;
    }
    g_indicator.layer = layer;
    return true;
}

bool built(int layer)
{
    return g_indicator.layer == layer && afp_clips::valid(g_indicator.words.clip)
        && afp_clips::valid(g_indicator.milliseconds.clip);
}

float blink()
{
    const auto now = std::chrono::steady_clock::now().time_since_epoch();
    return now % blink_period < bright_part ? 1.0F : dimmed;
}

void show_letters(const Line& line, std::span<const char* const> sprites)
{
    for (std::size_t i = 0; i < line.letters.size(); ++i) {
        afp_clips::set_visible(line.letters[i], i < sprites.size());
        if (i < sprites.size()) {
            afp_clips::show_bitmap(line.letters[i], sprites[i]);
        }
    }
}

void place(const Line& line, std::size_t letters, float centre, const Placement& placement)
{
    const auto where = static_cast<std::size_t>(fast_slow_options::place());
    const float width = placement.letter_pitch * static_cast<float>(letters);
    afp_clips::set_position(
        line.clip, centre - width * units::half, placement.text_top - placement.letter_top + place_shifts[where]);
}

void show(Line& line, const std::optional<Judgement>& judgement, std::span<const char* const> sprites)
{
    afp_clips::set_visible(line.clip, judgement.has_value());
    if (!judgement) {
        return;
    }
    if (line.shown != judgement) {
        show_letters(line, sprites);
        line.shown = judgement;
    }
    const bool swapped = fast_slow_options::swapped();
    afp_clips::set_color(
        line.clip, fast_slow_style::painted(fast_slow_style::tone_of(*judgement, swapped), alpha * blink()));
}

std::optional<Judgement> latest(const std::optional<near_timing::Grade>& widest)
{
    if (!widest || fast_slow_options::place() == fast_slow_options::Place::off) {
        return std::nullopt;
    }
    return near_timing::latest_within(shown_for, *widest);
}

double early_milliseconds(const Judgement& judgement)
{
    return -static_cast<double>(judgement.offset) * units::milliseconds_per_second / judgement_ticks_per_second;
}

}

void update(int afp_layer, const Placement& placement)
{
    if (!built(afp_layer) && !build(afp_layer, placement)) {
        return;
    }
    const std::optional<Judgement> word = latest(fast_slow_options::words());
    const std::optional<Judgement> time = latest(fast_slow_options::milliseconds());
    const float shift = word && time ? side_shift : 0.0F;
    if (word) {
        place(g_indicator.words, fast_slow_style::labels.front().letters.size(), placement.centre_x - shift, placement);
    }
    show(g_indicator.words, word,
        word ? std::span<const char* const>(fast_slow_style::label_of(word->timing()).letters)
             : std::span<const char* const>{});
    const millisecond_text::Letters letters
        = time ? millisecond_text::of_early(early_milliseconds(*time)) : millisecond_text::Letters{};
    if (time) {
        place(g_indicator.milliseconds, letters.count, placement.centre_x + shift, placement);
    }
    show(g_indicator.milliseconds, time, letters.shown());
}

}
