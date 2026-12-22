#include "games/vivid_wave/clip_placing_steps.h"

#include "core/memory.h"
#include "features/placing_steps.h"
#include "games/vivid_wave/code_hooks.h"
#include "games/vivid_wave/menu_motion.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <array>
#include <cstdint>

namespace dilemma::vivid_wave::clip_placing_steps {

namespace {

using clip_follow::WordKind;
using placing_steps::PlacedWords;
using placing_steps::WordKinds;

constexpr CodeSite place_font{0x60D500, {0x40, 0x53, 0x48, 0x81, 0xEC}};
constexpr CodeSite font_is_placed{0x60D6FC, {0x48, 0x81, 0xC4, 0x90, 0x00}};
constexpr CodeSite place_text{0x60E610, {0x40, 0x53, 0x56, 0x48, 0x83}};
constexpr CodeSite text_is_placed{0x60E820, {0x48, 0x83, 0xC4, 0x78, 0x5E}};
constexpr CodeSite narrow_text_is_placed{0x60E82E, {0x48, 0x83, 0xC4, 0x78, 0x5E}};

constexpr Field<PlacedWords> font_words{0x8};
constexpr Field<PlacedWords> text_words{0x108};
constexpr Field<std::uint8_t> text_is_shown{0x150};
constexpr Field<std::uint8_t> font_takes_clip_color{0x62};
constexpr Field<std::uint8_t> text_takes_clip_width{0x16D};

constexpr WordKinds own_color_font_kinds
    = placing_steps::with(placing_steps::font_kinds, placing_steps::own_font_color);
constexpr WordKinds text_kinds = placing_steps::with(placing_steps::text_kinds, {18, 1, WordKind::kept});
constexpr WordKinds own_limit_text_kinds = placing_steps::with(text_kinds, placing_steps::own_text_width_limit);

using PlaceOnClip = void (*)(std::uintptr_t object);

void record(std::uintptr_t object, const CodeSite& site, const placing_steps::Step& step)
{
    if (!menu_motion::replaying()) {
        placing_steps::record({.object = object,
            .place = [object, rva = site.rva] { function_at<PlaceOnClip>(game::address(rva))(object); },
            .placed = step.placed,
            .kinds = step.kinds});
    }
}

void on_font(safetyhook::Context& ctx)
{
    const bool from_clip = font_takes_clip_color.get(ctx.rcx) != 0;
    record(ctx.rcx, place_font,
        {.placed = font_words, .kinds = from_clip ? &placing_steps::font_kinds : &own_color_font_kinds});
}

void on_text(safetyhook::Context& ctx)
{
    const bool from_clip = text_takes_clip_width.get(ctx.rcx) != 0;
    record(ctx.rcx, place_text, {.placed = text_words, .kinds = from_clip ? &text_kinds : &own_limit_text_kinds});
}

void is_placed(std::uintptr_t object)
{
    if (menu_motion::replaying()) {
        placing_steps::motion_placed(object);
    } else {
        placing_steps::frame_placed(object);
    }
}

void on_placed(safetyhook::Context& ctx)
{
    is_placed(ctx.rbx);
}

void on_text_done(safetyhook::Context& ctx)
{
    if (text_is_shown.get(ctx.rbx) != 0) {
        is_placed(ctx.rbx);
    }
}

constexpr std::array hooks{
    CodeHook{place_font, on_font},
    CodeHook{font_is_placed, on_placed},
    CodeHook{place_text, on_text},
    CodeHook{text_is_placed, on_placed},
    CodeHook{narrow_text_is_placed, on_text_done},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

}
