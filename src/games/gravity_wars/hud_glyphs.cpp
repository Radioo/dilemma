#include "games/gravity_wars/hud_glyphs.h"

#include "core/memory.h"
#include "games/gravity_wars/edition.h"
#include "games/gravity_wars/offset_layout.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

namespace dilemma::gravity_wars::hud_glyphs {

namespace {

namespace layout = offset_layout;

using ChangeSprite = int(__cdecl*)(std::int32_t afp_layer, const char* sprite);

constexpr PerEdition<std::uintptr_t> sprite_create{.gravity_wars = 0x1E4380, .heavenly_haven = 0x23F040};
constexpr std::uintptr_t set_sprite_in_heavenly_haven = 0x241E60;
constexpr int priority_below_panel = 10;
constexpr int highest_layer_in_heavenly_haven = 100;
constexpr std::uint32_t glyph_order = 0x80000001;

template <typename Fn> Fn method(std::uintptr_t object, std::uintptr_t slot)
{
    return function_at<Fn>(read<std::uintptr_t>(read<std::uintptr_t>(object) + slot));
}

}

int priority_over(std::uintptr_t panel)
{
    const int panel_priority = method<int(__thiscall*)(std::uintptr_t)>(panel, layout::BM2DLayer::priority_slot)(panel);
    return running_edition() == Edition::heavenly_haven ? highest_layer_in_heavenly_haven - panel_priority - 1
                                                        : panel_priority - priority_below_panel;
}

std::uintptr_t create(int priority, float scale)
{
    const std::uintptr_t pool = game::address(*layout::globals::sprite_pool);
    const std::uintptr_t name = address_of(font.digits[0]);
    const auto argument = static_cast<std::uintptr_t>(priority);
    const auto call = running_edition() == Edition::heavenly_haven
        ? register_calls::RecordedCall{.eax = name, .ecx = pool, .first = argument}
        : register_calls::RecordedCall{.eax = pool, .edi = name, .first = argument};
    const int created = register_calls::eax_of_recorded_call(game::address(*sprite_create), call);
    const auto glyph = static_cast<std::uintptr_t>(static_cast<std::uint32_t>(created));
    if (glyph == 0) {
        return 0;
    }
    method<void(__thiscall*)(std::uintptr_t, float)>(glyph, layout::CSprite::set_scale_slot)(glyph, scale);
    method<void(__thiscall*)(std::uintptr_t, std::uint32_t)>(glyph, layout::CSprite::set_order_slot)(
        glyph, glyph_order);
    set_visible(glyph, false);
    return glyph;
}

void release(std::uintptr_t glyph)
{
    method<void(__thiscall*)(std::uintptr_t)>(glyph, layout::CSprite::release_slot)(glyph);
}

void show_sprite(std::uintptr_t glyph, const char* sprite)
{
    if (running_edition() == Edition::heavenly_haven) {
        register_calls::eax_of_recorded_call(
            game::address(set_sprite_in_heavenly_haven), {.esi = address_of(sprite), .first = glyph});
        return;
    }
    function_at<ChangeSprite>(layout::globals::change_sprite_in_gravity_wars.get())(
        layout::CSprite::afp_layer.get(glyph), sprite);
}

void set_visible(std::uintptr_t layer, bool visible)
{
    method<void(__thiscall*)(std::uintptr_t, bool)>(layer, layout::CSprite::set_visible_slot)(layer, visible);
}

void set_position(std::uintptr_t layer, std::int32_t x, std::int32_t y)
{
    method<void(__thiscall*)(std::uintptr_t, std::int32_t, std::int32_t)>(layer, layout::CSprite::set_position_slot)(
        layer, x, y);
}

void set_multiply(std::uintptr_t layer, const afp_math::Channels& color)
{
    method<void(__thiscall*)(std::uintptr_t, const float*)>(layer, layout::CSprite::set_color_slot)(
        layer, color.data());
}

void set_add(std::uintptr_t layer, const afp_math::Channels& color)
{
    method<void(__thiscall*)(std::uintptr_t, const float*)>(layer, layout::CSprite::set_added_color_slot)(
        layer, color.data());
}

}
