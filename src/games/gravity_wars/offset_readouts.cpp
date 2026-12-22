#include "games/gravity_wars/offset_readouts.h"

#include "core/memory.h"
#include "core/offset_text.h"
#include "features/play_offsets.h"
#include "games/gravity_wars/offset_layout.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

namespace dilemma::gravity_wars::offset_readouts {

namespace {

namespace offsets = dilemma::play_offsets;
namespace layout = offset_layout;

using Glyphs = std::array<std::uintptr_t, offset_text::most_glyphs>;
using ChangeSprite = int(__cdecl*)(std::int32_t afp_layer, const char* sprite);

constexpr PerEdition<std::uintptr_t> sprite_create{.gravity_wars = 0x1E4380, .heavenly_haven = 0x23F040};
constexpr std::uintptr_t set_sprite_in_heavenly_haven = 0x241E60;
constexpr offset_text::Font timing_font{
    .digits = {"h_hi_bpm_00", "h_hi_bpm_01", "h_hi_bpm_02", "h_hi_bpm_03", "h_hi_bpm_04", "h_hi_bpm_05", "h_hi_bpm_06",
        "h_hi_bpm_07", "h_hi_bpm_08", "h_hi_bpm_09"},
    .plus = "h_hi_bpm_plus",
    .minus = "h_hi_bpm_minus"};
constexpr std::array<int, offsets::settings> first_cells{-11, -7};
constexpr int priority_below_panel = 10;
constexpr int highest_layer_in_heavenly_haven = 100;
constexpr float glyph_scale = 0.8F;
constexpr std::uint32_t glyph_order = 0x80000001;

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

template <typename Fn> Fn method(std::uintptr_t object, std::uintptr_t slot)
{
    return function_at<Fn>(read<std::uintptr_t>(read<std::uintptr_t>(object) + slot));
}

void change_sprite(std::uintptr_t glyph, const char* sprite)
{
    if (running_edition() == Edition::heavenly_haven) {
        register_calls::eax_of_recorded_call(
            game::address(set_sprite_in_heavenly_haven), {.esi = address_of(sprite), .first = glyph});
        return;
    }
    function_at<ChangeSprite>(layout::globals::change_sprite_in_gravity_wars.get())(
        layout::CSprite::afp_layer.get(glyph), sprite);
}

std::uintptr_t create_glyph(int priority)
{
    const std::uintptr_t pool = game::address(*layout::globals::sprite_pool);
    const std::uintptr_t name = address_of(timing_font.digits[0]);
    const auto argument = static_cast<std::uintptr_t>(priority);
    const auto call = running_edition() == Edition::heavenly_haven
        ? register_calls::RecordedCall{.eax = name, .ecx = pool, .first = argument}
        : register_calls::RecordedCall{.eax = pool, .edi = name, .first = argument};
    const int glyph = register_calls::eax_of_recorded_call(game::address(*sprite_create), call);
    const auto object = static_cast<std::uintptr_t>(static_cast<std::uint32_t>(glyph));
    if (object == 0) {
        return 0;
    }
    method<void(__thiscall*)(std::uintptr_t, float)>(object, layout::CSprite::set_scale_slot)(object, glyph_scale);
    method<void(__thiscall*)(std::uintptr_t, std::uint32_t)>(object, layout::CSprite::set_order_slot)(
        object, glyph_order);
    method<void(__thiscall*)(std::uintptr_t, bool)>(object, layout::CSprite::set_visible_slot)(object, false);
    return object;
}

int priority_over(std::uintptr_t panel)
{
    const int panel_priority = method<int(__thiscall*)(std::uintptr_t)>(panel, layout::BM2DLayer::priority_slot)(panel);
    return running_edition() == Edition::heavenly_haven ? highest_layer_in_heavenly_haven - panel_priority - 1
                                                        : panel_priority - priority_below_panel;
}

void create_glyphs(std::uintptr_t hi_speed)
{
    const int priority = priority_over(layout::cLcHiSpeed::panel.get(hi_speed));
    g_readouts = Readouts{.owner = hi_speed};
    for (Glyphs& glyphs : g_readouts.glyphs) {
        for (std::uintptr_t& glyph : glyphs) {
            glyph = create_glyph(priority);
        }
    }
}

void for_each_glyph(auto visit)
{
    constexpr std::size_t glyph_count = offsets::settings * offset_text::most_glyphs;
    for (std::size_t index = 0; index < glyph_count; ++index) {
        const std::size_t setting = index / offset_text::most_glyphs;
        const std::size_t cell = index % offset_text::most_glyphs;
        const std::uintptr_t glyph = g_readouts.glyphs[setting][cell];
        if (glyph != 0) {
            visit(glyph, setting, cell);
        }
    }
}

void place(std::uintptr_t hi_speed, const Spot& spot)
{
    const std::uintptr_t color = hi_speed + *layout::cLcHiSpeed::timing_color;
    for_each_glyph([&](std::uintptr_t glyph, std::size_t setting, std::size_t cell) {
        const int column = first_cells[setting] + static_cast<int>(cell);
        method<void(__thiscall*)(std::uintptr_t, std::uintptr_t)>(glyph, layout::CSprite::set_color_slot)(glyph, color);
        method<void(__thiscall*)(std::uintptr_t, std::int32_t, std::int32_t)>(
            glyph, layout::CSprite::set_position_slot)(glyph, spot.right + column * spot.pitch, spot.top);
    });
}

void write_values(bool visible)
{
    for_each_glyph([&](std::uintptr_t glyph, std::size_t setting, std::size_t cell) {
        const offset_text::Text text = offset_text::of(offsets::value(setting));
        const bool drawn = visible && cell < text.count;
        if (drawn) {
            change_sprite(glyph, offset_text::sprite_of(timing_font, text.glyphs[cell]));
        }
        method<void(__thiscall*)(std::uintptr_t, bool)>(glyph, layout::CSprite::set_visible_slot)(glyph, drawn);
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
    for_each_glyph([](std::uintptr_t glyph, std::size_t, std::size_t) {
        method<void(__thiscall*)(std::uintptr_t)>(glyph, layout::CSprite::release_slot)(glyph);
    });
    g_readouts = Readouts{};
}

}
