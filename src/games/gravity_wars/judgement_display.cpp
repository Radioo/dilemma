#include "games/gravity_wars/judgement_display.h"

#include "core/afp_math.h"
#include "core/early_late.h"
#include "core/memory.h"
#include "core/offset_text.h"
#include "features/fast_slow_options.h"
#include "features/near_timing.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/hud_glyphs.h"
#include "games/gravity_wars/player_params.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdlib>
#include <optional>
#include <utility>

namespace dilemma::gravity_wars::judgement_display {

namespace {

namespace options = fast_slow_options;
using near_timing::Grade;
using near_timing::Judgement;
using near_timing::Timing;
using player_params::Param;

constexpr PerEdition<CodeSite> early_late_judged{
    .gravity_wars{0x1E280, {0x81, 0xC1, 0x50, 0x07, 0x00}},
    .heavenly_haven{0x1DE20, {0x81, 0xC1, 0x64, 0x07, 0x00}},
};
constexpr PerEdition<CodeSite> words_update{
    .gravity_wars{0x1D806, {0x8D, 0xB5, 0x50, 0x07, 0x00}},
    .heavenly_haven{0x1D2E7, {0x8D, 0xB5, 0x64, 0x07, 0x00}},
};
constexpr PerEdition<CodeSite> words_release{
    .gravity_wars{0x1C2B0, {0x56, 0x8B, 0xF0, 0x57, 0x83}},
    .heavenly_haven{0x1BD50, {0x56, 0x8B, 0xF0, 0x57, 0x83}},
};
constexpr PerEdition<std::uintptr_t> words_in_hud{.gravity_wars = 0x750, .heavenly_haven = 0x764};

namespace early_late_words {
constexpr Field<std::array<std::uintptr_t, near_timing::timings>> layers{0x04};
constexpr Field<std::int32_t> frames_left{0x0C};
}

using Tone = std::array<float, 3>;

constexpr float byte = 255.0F;
constexpr PerEdition<std::array<Tone, near_timing::timings>> tones{
    .gravity_wars{Tone{0xFF / byte, 0x6E / byte, 0x28 / byte}, Tone{0x35 / byte, 0xC0 / byte, 0xD0 / byte}},
    .heavenly_haven{Tone{0xFB / byte, 0x64 / byte, 0x8A / byte}, Tone{0x54 / byte, 0xD6 / byte, 0xFF / byte}},
};
constexpr float paleness = 0.5F;
constexpr std::int32_t centre = 360;
constexpr std::int32_t words_beside_number = 326;
constexpr std::int32_t number_beside_words = 418;
constexpr float digit_scale = 1.25F;
constexpr std::int32_t digit_pitch = 17;
constexpr std::int32_t half_digit_height = 7;
constexpr PerEdition<std::array<std::int32_t, 5>> place_heights{
    .gravity_wars{720, 530, 380, -100, 858}, .heavenly_haven{706, 530, 380, -100, 858}};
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
    std::uintptr_t hud = 0;
    std::array<std::uintptr_t, offset_text::most_glyphs> glyphs{};
    std::optional<Spot> words;
    std::optional<Number> number;
};

Display g_display;
safetyhook::MidHook g_judged_hook;
safetyhook::MidHook g_words_update_hook;
safetyhook::MidHook g_words_release_hook;

Tone tone_of(const Judgement& judgement)
{
    if (judgement.grade == Grade::exact) {
        return {1.0F, 1.0F, 1.0F};
    }
    const bool other = options::swapped() == (judgement.timing() == Timing::fast);
    Tone tone = tones->at(other ? 1 : 0);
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
    const std::optional<Judgement> judgement = record(static_cast<std::int32_t>(ctx.eax));
    if (!judgement) {
        return;
    }
    const std::optional<Grade> widest = options::words();
    const std::int32_t offset = early_late::offset_with_word(
        judgement->offset, {.nears = widest.has_value(), .criticals = widest == Grade::critical});
    ctx.eax = static_cast<std::uintptr_t>(offset);
    const auto layers = early_late_words::layers.get(ctx.ecx + *words_in_hud);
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
            hud_glyphs::set_position(
                glyph, number->centre.x + half_cells * digit_pitch / 2, number->centre.y - half_digit_height);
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

void create(std::uintptr_t hud, std::uintptr_t word_layer)
{
    const int priority = hud_glyphs::priority_over(word_layer);
    g_display = Display{.hud = hud};
    for (std::uintptr_t& glyph : g_display.glyphs) {
        glyph = hud_glyphs::create(priority, digit_scale);
    }
}

void on_words_update(safetyhook::Context& ctx)
{
    const std::uintptr_t words = ctx.ebp + *words_in_hud;
    const std::uintptr_t word_layer = early_late_words::layers.get(words).front();
    if (word_layer == 0) {
        return;
    }
    if (g_display.hud != ctx.ebp) {
        create(ctx.ebp, word_layer);
    }
    const std::optional<Judgement> judgement = latest_number();
    const bool both = judgement && early_late_words::frames_left.get(words) > 0;
    const std::int32_t height = place_heights->at(static_cast<std::size_t>(player_params::get(Param::judgement_place)));
    place_words(words, {.x = both ? words_beside_number : centre, .y = height});
    show_number(judgement.transform([&](const Judgement& shown) {
        return Number{.judgement = shown,
            .centre{.x = both ? number_beside_words : centre, .y = height},
            .swapped = options::swapped()};
    }));
}

void on_words_release(safetyhook::Context& ctx)
{
    if (g_display.hud == 0 || ctx.eax != g_display.hud + *words_in_hud) {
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

}

bool install()
{
    const std::array sites{*early_late_judged, *words_update, *words_release};
    if (!player_params::matches_build()
        || !std::ranges::all_of(sites, [](const CodeSite& site) { return game::matches(site); })) {
        return false;
    }
    g_judged_hook = game::mid_hook_at(*early_late_judged, on_judged);
    g_words_update_hook = game::mid_hook_at(*words_update, on_words_update);
    g_words_release_hook = game::mid_hook_at(*words_release, on_words_release);
    return g_judged_hook && g_words_update_hook && g_words_release_hook;
}

int place_choice()
{
    return early_late::other_order_of_places(player_params::get(Param::judgement_place));
}

void choose_place(int place)
{
    player_params::set(Param::judgement_place, early_late::other_order_of_places(place));
}

}
