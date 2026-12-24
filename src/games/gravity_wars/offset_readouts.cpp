#include "games/gravity_wars/offset_readouts.h"

#include "core/afp_math.h"
#include "core/memory.h"
#include "core/offset_text.h"
#include "features/play_offsets.h"
#include "games/gravity_wars/hud_glyphs.h"
#include "games/gravity_wars/offset_layout.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace dilemma::gravity_wars::offset_readouts {

namespace {

namespace offsets = dilemma::play_offsets;
namespace layout = offset_layout;

using Glyphs = std::array<std::uintptr_t, offset_text::offset_glyphs>;

constexpr std::array<int, offsets::settings> first_cells{-11, -7};
constexpr float glyph_scale = 0.8F;

struct Spot {
    std::int32_t right = 0;
    std::int32_t top = 0;
    std::int32_t pitch = 0;

    bool operator==(const Spot&) const = default;
};

struct Readouts {
    std::uintptr_t owner = 0;
    std::array<Glyphs, offsets::settings> glyphs{};
    std::array<std::optional<int>, offsets::settings> values{};
    std::optional<Spot> spot;
    std::optional<bool> visible;
};

Readouts g_readouts;

void create_glyphs(std::uintptr_t hi_speed)
{
    const int priority = hud_glyphs::priority_over(layout::cLcHiSpeed::panel.get(hi_speed));
    g_readouts = Readouts{.owner = hi_speed};
    for (Glyphs& glyphs : g_readouts.glyphs) {
        for (std::uintptr_t& glyph : glyphs) {
            glyph = hud_glyphs::create(priority, glyph_scale);
        }
    }
}

void for_each_glyph(auto visit)
{
    constexpr std::size_t glyph_count = offsets::settings * offset_text::offset_glyphs;
    for (std::size_t index = 0; index < glyph_count; ++index) {
        const std::size_t setting = index / offset_text::offset_glyphs;
        const std::size_t cell = index % offset_text::offset_glyphs;
        const std::uintptr_t glyph = g_readouts.glyphs[setting][cell];
        if (glyph != 0) {
            visit(glyph, setting, cell);
        }
    }
}

void place(std::uintptr_t hi_speed, const Spot& spot)
{
    const auto color = read<afp_math::Channels>(hi_speed + *layout::cLcHiSpeed::timing_color);
    for_each_glyph([&](std::uintptr_t glyph, std::size_t setting, std::size_t cell) {
        const int column = first_cells[setting] + static_cast<int>(cell);
        hud_glyphs::set_multiply(glyph, color);
        hud_glyphs::set_position(glyph, spot.right + column * spot.pitch, spot.top);
    });
}

void write_values(bool visible)
{
    for_each_glyph([&](std::uintptr_t glyph, std::size_t setting, std::size_t cell) {
        const offset_text::Text text = offset_text::of(offsets::value(setting));
        const bool drawn = visible && cell < text.count;
        if (drawn) {
            hud_glyphs::show_sprite(glyph, offset_text::sprite_of(hud_glyphs::font, text.glyphs[cell]));
        }
        hud_glyphs::set_visible(glyph, drawn);
    });
}

bool values_changed()
{
    bool changed = false;
    for (std::size_t setting = 0; setting < offsets::settings; ++setting) {
        const int value = offsets::value(setting);
        changed = changed || g_readouts.values[setting] != value;
        g_readouts.values[setting] = value;
    }
    return changed;
}

}

void show(std::uintptr_t hi_speed)
{
    if (g_readouts.owner != hi_speed) {
        create_glyphs(hi_speed);
    }
    const Spot spot{.right = layout::cLcHiSpeed::number_right->get(hi_speed),
        .top = layout::cLcHiSpeed::number_top->get(hi_speed),
        .pitch = layout::cLcHiSpeed::digit_pitch->get(hi_speed)};
    if (g_readouts.spot != spot) {
        g_readouts.spot = spot;
        place(hi_speed, spot);
    }
    const bool visible = offsets::any_set() && layout::cLcHiSpeed::number_shown->get(hi_speed) != 0;
    const bool changed = values_changed();
    if (changed || g_readouts.visible != visible) {
        g_readouts.visible = visible;
        write_values(visible);
    }
}

void release(std::uintptr_t hi_speed)
{
    if (g_readouts.owner != hi_speed) {
        return;
    }
    for_each_glyph([](std::uintptr_t glyph, std::size_t, std::size_t) { hud_glyphs::release(glyph); });
    g_readouts = Readouts{};
}

}
