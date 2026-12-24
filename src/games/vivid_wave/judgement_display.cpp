#include "games/vivid_wave/judgement_display.h"

#include "core/afp_math.h"
#include "core/early_late.h"
#include "core/memory.h"
#include "core/offset_text.h"
#include "features/fast_slow_options.h"
#include "features/near_timing.h"
#include "games/vivid_wave/code_hooks.h"
#include "games/vivid_wave/hud_glyphs.h"
#include "games/vivid_wave/player_settings.h"

#include <safetyhook.hpp>

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <optional>
#include <utility>

namespace dilemma::vivid_wave::judgement_display {

namespace {

namespace options = fast_slow_options;
using near_timing::Grade;
using near_timing::Judgement;
using near_timing::Timing;

constexpr CodeSite word_judged{0x456D10, {0x8D, 0x42, 0x08, 0x83, 0xF8}};
constexpr CodeSite words_update{0x456BD0, {0x48, 0x89, 0x5C, 0x24, 0x08}};
constexpr CodeSite words_release{0x456DA0, {0x40, 0x57, 0x48, 0x83, 0xEC}};

namespace early_late_words {
constexpr Field<std::array<std::uintptr_t, near_timing::timings>> layers{0x08};
constexpr Field<std::int32_t> frames_left{0x18};
}

using Tone = std::array<float, 3>;

constexpr float byte = 255.0F;
constexpr std::array tones{Tone{0xFB / byte, 0x64 / byte, 0x8A / byte}, Tone{0x54 / byte, 0xD6 / byte, 0xFF / byte}};
constexpr float paleness = 0.5F;
constexpr std::int32_t centre = 540;
constexpr std::int32_t words_beside_number = 489;
constexpr std::int32_t number_beside_words = 612;
constexpr int number_priority = 66;
constexpr float digit_scale = 1.25F;
constexpr std::int32_t digit_pitch = 25;
constexpr std::int32_t half_digit_height = 15;
constexpr std::int32_t minus_drop = 5;
constexpr std::array place_heights{1059, 795, 570, -100, 1287};
constexpr std::chrono::milliseconds shown_for{750};

struct Spot {
    std::int32_t x = 0;
    std::int32_t y = 0;

    bool operator==(const Spot&) const = default;
};

struct Number {
    Judgement judgement;
    Spot centre;
    bool swapped = false;

    bool operator==(const Number&) const = default;
};

struct Display {
    std::uintptr_t words_object = 0;
    std::array<std::uintptr_t, offset_text::most_glyphs> glyphs{};
    std::optional<Spot> words;
    std::optional<Number> number;
};

Display g_display;

Tone tone_of(const Judgement& judgement)
{
    if (judgement.grade == Grade::exact) {
        return {1.0F, 1.0F, 1.0F};
    }
    const bool other = options::swapped() == (judgement.timing() == Timing::fast);
    Tone tone = tones.at(other ? 1 : 0);
    if (judgement.grade == Grade::critical) {
        for (float& channel : tone) {
            channel = channel * (1.0F - paleness) + paleness;
        }
    }
    return tone;
}

afp_math::Color word_color(const Judgement& judgement)
{
    if (options::swapped()) {
        const Tone tone = tone_of(judgement);
        return {{0.0F, 0.0F, 0.0F, 1.0F}, {tone[0], tone[1], tone[2], 0.0F}};
    }
    if (judgement.grade == Grade::near_hit) {
        return afp_math::no_tint;
    }
    constexpr float kept = 1.0F - paleness;
    return {{kept, kept, kept, 1.0F}, {paleness, paleness, paleness, 0.0F}};
}

std::optional<Judgement> record(std::int32_t offset)
{
    const std::int32_t size = std::abs(offset);
    if (size > early_late::widest_near) {
        return std::nullopt;
    }
    if (size > early_late::widest_critical) {
        near_timing::record(offset);
        return Judgement{.grade = Grade::near_hit, .offset = offset};
    }
    near_timing::record_critical(offset);
    return Judgement{.grade = Grade::critical, .offset = offset};
}

void on_judged(safetyhook::Context& ctx)
{
    const std::optional<Judgement> judgement = record(static_cast<std::int32_t>(ctx.rdx));
    if (!judgement) {
        return;
    }
    const std::optional<Grade> widest = options::words();
    const std::int32_t offset = early_late::offset_with_word(
        judgement->offset, {.nears = widest.has_value(), .criticals = widest == Grade::critical});
    ctx.rdx = static_cast<std::uint32_t>(offset);
    const auto layers = early_late_words::layers.get(ctx.rcx);
    const std::uintptr_t layer = layers.at(static_cast<std::size_t>(std::to_underlying(judgement->timing())));
    if (offset != 0 && layer != 0) {
        const afp_math::Color color = word_color(*judgement);
        hud_glyphs::set_multiply(layer, color.multiply);
        hud_glyphs::set_add(layer, color.add);
    }
}

void place_words(std::uintptr_t words, const Spot& spot)
{
    if (g_display.words == spot) {
        return;
    }
    g_display.words = spot;
    for (const std::uintptr_t layer : early_late_words::layers.get(words)) {
        if (layer != 0) {
            hud_glyphs::set_position(layer, spot.x, spot.y);
        }
    }
}

void show_number(const std::optional<Number>& number)
{
    if (g_display.number == number) {
        return;
    }
    g_display.number = number;
    const offset_text::Text text
        = number ? offset_text::of(early_late::early_milliseconds(number->judgement.offset)) : offset_text::Text{};
    const Tone tone = number ? tone_of(number->judgement) : Tone{};
    for (std::size_t cell = 0; cell < g_display.glyphs.size(); ++cell) {
        const std::uintptr_t glyph = g_display.glyphs.at(cell);
        if (glyph == 0) {
            continue;
        }
        if (number && cell < text.count) {
            const std::int32_t half_cells = 2 * static_cast<std::int32_t>(cell) - static_cast<std::int32_t>(text.count);
            hud_glyphs::show_sprite(glyph, offset_text::sprite_of(hud_glyphs::font, text.glyphs.at(cell)));
            hud_glyphs::set_multiply(glyph, {tone[0], tone[1], tone[2], 1.0F});
            const std::int32_t drop = text.glyphs.at(cell).mark == offset_text::Mark::minus ? minus_drop : 0;
            hud_glyphs::set_position(
                glyph, number->centre.x + half_cells * digit_pitch / 2, number->centre.y - half_digit_height + drop);
            hud_glyphs::set_visible(glyph, true);
        } else {
            hud_glyphs::set_visible(glyph, false);
        }
    }
}

std::optional<Judgement> latest_number()
{
    const std::optional<Grade> widest = options::milliseconds();
    if (!widest || place_choice() == std::to_underlying(options::Place::off)) {
        return std::nullopt;
    }
    return near_timing::latest_within(shown_for, *widest);
}

void create(std::uintptr_t words)
{
    g_display = Display{.words_object = words};
    for (std::uintptr_t& glyph : g_display.glyphs) {
        glyph = hud_glyphs::create(number_priority, digit_scale);
    }
}

void on_words_update(safetyhook::Context& ctx)
{
    const std::uintptr_t words = ctx.rcx;
    if (early_late_words::layers.get(words).front() == 0) {
        return;
    }
    if (g_display.words_object != words) {
        create(words);
    }
    const std::optional<Judgement> judgement = latest_number();
    const bool both = judgement && early_late_words::frames_left.get(words) > 0;
    const std::int32_t height
        = place_heights.at(static_cast<std::size_t>(player_settings::get(player_settings::judgement_place)));
    place_words(words, {.x = both ? words_beside_number : centre, .y = height});
    show_number(judgement.transform([&](const Judgement& shown) {
        return Number{.judgement = shown,
            .centre{.x = both ? number_beside_words : centre, .y = height},
            .swapped = options::swapped()};
    }));
}

void on_words_release(safetyhook::Context& ctx)
{
    if (g_display.words_object == 0 || ctx.rcx != g_display.words_object) {
        return;
    }
    for (const std::uintptr_t glyph : g_display.glyphs) {
        if (glyph != 0) {
            hud_glyphs::release(glyph);
        }
    }
    g_display = Display{};
    near_timing::reset();
}

constexpr std::array hooks{CodeHook{word_judged, on_judged}, CodeHook{words_update, on_words_update},
    CodeHook{words_release, on_words_release}};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

int place_choice()
{
    return early_late::other_order_of_places(player_settings::get(player_settings::judgement_place));
}

void choose_place(int place)
{
    player_settings::set(player_settings::judgement_place, early_late::other_order_of_places(place));
}

}
