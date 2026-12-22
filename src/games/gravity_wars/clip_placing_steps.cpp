#include "games/gravity_wars/clip_placing_steps.h"

#include "core/memory.h"
#include "features/placing_steps.h"
#include "games/gravity_wars/edition_hooks.h"
#include "games/gravity_wars/menu_motion.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <array>

namespace dilemma::gravity_wars::clip_placing_steps {

namespace {

using clip_follow::WordKind;
using placing_steps::KindRange;
using placing_steps::PlacedWords;
using placing_steps::WordKinds;
using register_calls::RecordedCall;

struct PlacedPart {
    Field<PlacedWords> words;
    const WordKinds* kinds;
};

constexpr PerEdition<CodeSite> place_font{
    .gravity_wars{0x1AAB30, {0x83, 0xEC, 0x18, 0x53, 0x55}},
    .heavenly_haven{0x1ED580, {0x83, 0xEC, 0x18, 0x53, 0x55}},
};
constexpr PerEdition<CodeSite> place_text{
    .gravity_wars{0x1AB050, {0x83, 0xEC, 0x1C, 0x55, 0x8B}},
    .heavenly_haven{0x1EDAC0, {0x83, 0xEC, 0x1C, 0x55, 0x8B}},
};
constexpr PerEdition<CodeSite> place_text_box{
    .gravity_wars{0x1AC30, {0x83, 0xEC, 0x24, 0x80, 0x3F}},
    .heavenly_haven{0x1A4E0, {0x83, 0xEC, 0x24, 0x80, 0x3F}},
};
constexpr PerEdition<CodeSite> place_bonus_list{
    .gravity_wars{0x12CDC0, {0x83, 0xEC, 0x20, 0x53, 0x8B}},
    .heavenly_haven{0x142BF0, {0x83, 0xEC, 0x20, 0x53, 0x8B}},
};
constexpr PerEdition<CodeSite> font_is_placed{
    .gravity_wars{0x1AAC47, {0x5D, 0x5B, 0x83, 0xC4, 0x18}},
    .heavenly_haven{0x1ED697, {0x5D, 0x5B, 0x83, 0xC4, 0x18}},
};
constexpr PerEdition<CodeSite> text_is_placed{
    .gravity_wars{0x1AB213, {0x5F, 0x5E, 0x5D, 0x83, 0xC4}},
    .heavenly_haven{0x1EDC83, {0x5F, 0x5E, 0x5D, 0x83, 0xC4}},
};
constexpr PerEdition<CodeSite> narrow_text_is_placed{
    .gravity_wars{0x1AB205, {0x5D, 0x83, 0xC4, 0x1C, 0xC2}},
    .heavenly_haven{0x1EDC75, {0x5D, 0x83, 0xC4, 0x1C, 0xC2}},
};
constexpr PerEdition<CodeSite> text_box_is_placed{
    .gravity_wars{0x1AD64, {0x5E, 0x5D, 0x83, 0xC4, 0x24}},
    .heavenly_haven{0x1A614, {0x5E, 0x5D, 0x83, 0xC4, 0x24}},
};
constexpr PerEdition<CodeSite> bonus_list_is_placed{
    .gravity_wars{0x12CE9E, {0x5E, 0x5B, 0x83, 0xC4, 0x20}},
    .heavenly_haven{0x142CCE, {0x5E, 0x5B, 0x83, 0xC4, 0x20}},
};

constexpr WordKinds text_box_kinds = placing_steps::kinds_of(std::array{KindRange{10, 14, WordKind::real}});
constexpr WordKinds bonus_list_kinds = placing_steps::kinds_of(
    std::array{KindRange{0, placing_steps::placed_words, WordKind::kept}, KindRange{9, 4, WordKind::whole}});

constexpr WordKinds font_kinds = placing_steps::with(placing_steps::font_kinds, {24, 1, WordKind::kept});
constexpr WordKinds own_color_font_kinds = placing_steps::with(font_kinds, placing_steps::own_font_color);
constexpr WordKinds text_kinds = placing_steps::with(placing_steps::text_kinds, {16, 1, WordKind::kept});
constexpr WordKinds own_limit_text_kinds = placing_steps::with(text_kinds, placing_steps::own_text_width_limit);

constexpr PlacedPart font{.words{0x4}, .kinds = &font_kinds};
constexpr PlacedPart own_color_font{.words = font.words, .kinds = &own_color_font_kinds};
constexpr PlacedPart text{.words{0x108}, .kinds = &text_kinds};
constexpr PlacedPart own_limit_text{.words = text.words, .kinds = &own_limit_text_kinds};
constexpr PlacedPart text_box{.words{0x424}, .kinds = &text_box_kinds};
constexpr PlacedPart bonus_list{.words{0x24}, .kinds = &bonus_list_kinds};

void record(std::uintptr_t object, const PlacedPart& part, const CodeSite& site, const RecordedCall& call)
{
    if (!menu_motion::replaying()) {
        placing_steps::record({.object = object,
            .place = [rva = site.rva, call] { register_calls::eax_of_recorded_call(game::address(rva), call); },
            .placed = part.words,
            .kinds = part.kinds});
    }
}

std::uintptr_t first_argument(const safetyhook::Context& ctx)
{
    return read<std::uintptr_t>(ctx.esp + sizeof(std::uintptr_t));
}

constexpr Field<std::uint8_t> font_takes_clip_color{0x5E};
constexpr Field<std::uint8_t> text_takes_clip_width{0x165};

void on_font(safetyhook::Context& ctx)
{
    const PlacedPart& part = font_takes_clip_color.get(ctx.ecx) != 0 ? font : own_color_font;
    record(ctx.ecx, part, *place_font, {.ecx = ctx.ecx});
}

void on_text(safetyhook::Context& ctx)
{
    const std::uintptr_t object = first_argument(ctx);
    const PlacedPart& part = text_takes_clip_width.get(object) != 0 ? text : own_limit_text;
    record(object, part, *place_text, {.first = object});
}

void on_text_box(safetyhook::Context& ctx)
{
    record(ctx.edi, text_box, *place_text_box, {.edi = ctx.edi});
}

void on_bonus_list(safetyhook::Context& ctx)
{
    record(ctx.edi, bonus_list, *place_bonus_list, {.eax = ctx.eax, .edi = ctx.edi, .first = first_argument(ctx)});
}

void is_placed(std::uintptr_t object)
{
    if (menu_motion::replaying()) {
        placing_steps::motion_placed(object);
    } else {
        placing_steps::frame_placed(object);
    }
}

constexpr Field<std::uint8_t> text_is_shown{0x148};

void on_text_placed(safetyhook::Context& ctx)
{
    if (text_is_shown.get(ctx.ebp) != 0) {
        is_placed(ctx.ebp);
    }
}

void on_held_in_ebp_placed(safetyhook::Context& ctx)
{
    is_placed(ctx.ebp);
}

void on_held_in_edi_placed(safetyhook::Context& ctx)
{
    is_placed(ctx.edi);
}

constexpr std::array hooks{
    EditionHook{place_font, on_font},
    EditionHook{place_text, on_text},
    EditionHook{place_text_box, on_text_box},
    EditionHook{place_bonus_list, on_bonus_list},
    EditionHook{font_is_placed, on_held_in_ebp_placed},
    EditionHook{text_is_placed, on_text_placed},
    EditionHook{narrow_text_is_placed, on_held_in_ebp_placed},
    EditionHook{text_box_is_placed, on_held_in_edi_placed},
    EditionHook{bonus_list_is_placed, on_held_in_edi_placed},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return edition_hooks::install(hooks, g_hooks);
}

}
