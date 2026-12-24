#include "games/vivid_wave/hud_glyphs.h"

#include "core/memory.h"
#include "hook/game_module.h"

namespace dilemma::vivid_wave::hud_glyphs {

namespace {

constexpr std::uintptr_t sprite_pool_rva = 0x958250;
constexpr game::Function<std::uintptr_t (*)(std::uintptr_t, const char*, int)> create_sprite{0x244870};
constexpr game::Function<void (*)(std::uintptr_t, const char*)> change_sprite{0x24B870};
constexpr std::uint32_t glyph_order = 0x80000001;

namespace CSprite {
constexpr std::uintptr_t release = 0x20;
constexpr std::uintptr_t set_visible = 0x28;
constexpr std::uintptr_t set_position = 0x48;
constexpr std::uintptr_t set_multiply = 0xA8;
constexpr std::uintptr_t set_add = 0xB8;
constexpr std::uintptr_t set_scale = 0xD8;
constexpr std::uintptr_t set_order = 0x100;
}

template <typename Fn> Fn method(std::uintptr_t object, std::uintptr_t slot)
{
    return function_at<Fn>(read<std::uintptr_t>(read<std::uintptr_t>(object) + slot));
}

}

std::uintptr_t create(int priority, float scale)
{
    const std::uintptr_t glyph = create_sprite.get()(game::address(sprite_pool_rva), font.digits[0], priority);
    if (glyph == 0) {
        return 0;
    }
    method<void (*)(std::uintptr_t, float)>(glyph, CSprite::set_scale)(glyph, scale);
    method<void (*)(std::uintptr_t, std::uint32_t)>(glyph, CSprite::set_order)(glyph, glyph_order);
    set_visible(glyph, false);
    return glyph;
}

void release(std::uintptr_t glyph)
{
    method<void (*)(std::uintptr_t)>(glyph, CSprite::release)(glyph);
}

void show_sprite(std::uintptr_t glyph, const char* sprite)
{
    change_sprite.get()(glyph, sprite);
}

void set_visible(std::uintptr_t layer, bool visible)
{
    method<void (*)(std::uintptr_t, bool)>(layer, CSprite::set_visible)(layer, visible);
}

void set_position(std::uintptr_t layer, std::int32_t x, std::int32_t y)
{
    method<void (*)(std::uintptr_t, std::int32_t, std::int32_t)>(layer, CSprite::set_position)(layer, x, y);
}

void set_multiply(std::uintptr_t layer, const afp_math::Channels& color)
{
    method<void (*)(std::uintptr_t, const float*)>(layer, CSprite::set_multiply)(layer, color.data());
}

void set_add(std::uintptr_t layer, const afp_math::Channels& color)
{
    method<void (*)(std::uintptr_t, const float*)>(layer, CSprite::set_add)(layer, color.data());
}

}
