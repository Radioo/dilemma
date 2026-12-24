#include "games/vivid_wave/draw_queues.h"

#include "core/clip_handles.h"
#include "core/memory.h"
#include "games/vivid_wave/sites.h"
#include "games/vivid_wave/text_lines.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace dilemma::vivid_wave::draw_queues {

namespace {

namespace sprites {
using SetVisible = void (*)(std::uintptr_t layer, int visible);
constexpr game::Global<std::uint32_t> used{0xDF8258};
constexpr std::uintptr_t slots = 0xBA8258;
constexpr std::uintptr_t slot_size = 0x250;
constexpr Field<SetVisible> set_visible{0x28};
}

namespace glyphs {
constexpr std::size_t priorities = 201;
using Nodes = std::array<std::uint32_t, priorities>;
using Lengths = std::array<std::uint16_t, priorities>;
constexpr game::Global<std::uint32_t> count{0xE11AD8};
constexpr game::Global<std::uintptr_t> first_nodes{0xE11AC0};
constexpr game::Global<std::uintptr_t> last_nodes{0xE11AC8};
constexpr game::Global<std::uintptr_t> next_nodes{0xE11AD0};
constexpr game::Global<std::uintptr_t> lengths{0xE108E0};
}

namespace text {
constexpr game::Global<std::uintptr_t> first_callback{0xFB8090};
constexpr game::Global<std::uintptr_t> callbacks_end{0xFB8098};
constexpr std::uintptr_t callback_size = 24;
constexpr Field<std::uintptr_t> callback_function{8};
constexpr Field<std::uintptr_t> callback_font{16};
constexpr CodeSite clear_callback{0x6053C0, {0xE9, 0xDB, 0x06, 0x00, 0x00}};
constexpr CodeSite clear_font{0x605AA0, {0x48, 0x83, 0xEC, 0x08, 0x80}};
}

namespace clip_lookups {
constexpr std::uintptr_t handles = 0xE11B50;
constexpr ClipHandles layout{.size = 0x218, .clip{0x200}};
constexpr game::Global<std::uint32_t> used{0xF1DB50};
}

using ClearFont = void (*)(std::uintptr_t font);

struct FontMark {
    std::uintptr_t font;
    std::uint32_t vertices;
};

struct Mark {
    std::uint32_t sprites = 0;
    std::uint32_t clip_lookups = 0;
    std::uint32_t glyphs = 0;
    glyphs::Nodes first_nodes{};
    glyphs::Nodes last_nodes{};
    glyphs::Lengths lengths{};
    std::vector<FontMark> fonts;
};

Mark g_mark;
bool g_text_kept = false;
safetyhook::MidHook g_clear_font_hook;

void on_clear_font(safetyhook::Context& ctx)
{
    if (g_text_kept) {
        ctx.rip = game::address(sites::return_only);
    }
}

template <typename Visit> void for_each_font(Visit visit)
{
    const std::uintptr_t clears = game::address(text::clear_callback.rva);
    const std::uintptr_t end = text::callbacks_end.get();
    for (std::uintptr_t callback = text::first_callback.get(); callback != end; callback += text::callback_size) {
        if (text::callback_function.get(callback) == clears) {
            visit(text::callback_font.get(callback));
        }
    }
}

void rewind_sprites()
{
    for (std::uint32_t i = g_mark.sprites; i < sprites::used.get(); ++i) {
        const std::uintptr_t slot = game::address(sprites::slots) + i * sprites::slot_size;
        sprites::set_visible.get(read<std::uintptr_t>(slot))(slot, 0);
    }
    sprites::used.set(g_mark.sprites);
}

void rewind_glyphs()
{
    glyphs::count.set(g_mark.glyphs);
    write(glyphs::first_nodes.get(), g_mark.first_nodes);
    write(glyphs::last_nodes.get(), g_mark.last_nodes);
    write(glyphs::lengths.get(), g_mark.lengths);
    for (const std::uint32_t last : g_mark.last_nodes) {
        if (last != 0) {
            write(glyphs::next_nodes.get() + last * sizeof(last), std::uint32_t{0});
        }
    }
}

void rewind_clip_lookups()
{
    clip_lookups::layout.empty(game::address(clip_lookups::handles), g_mark.clip_lookups, clip_lookups::used.get());
    clip_lookups::used.set(g_mark.clip_lookups);
}

}

bool install()
{
    if (!game::matches(text::clear_callback) || !game::matches(text::clear_font)) {
        return false;
    }
    g_clear_font_hook = game::mid_hook_at(text::clear_font, on_clear_font);
    return static_cast<bool>(g_clear_font_hook);
}

void mark_before_draws()
{
    g_text_kept = true;
    g_mark.sprites = sprites::used.get();
    g_mark.clip_lookups = clip_lookups::used.get();
    g_mark.glyphs = glyphs::count.get();
    g_mark.first_nodes = read<glyphs::Nodes>(glyphs::first_nodes.get());
    g_mark.last_nodes = read<glyphs::Nodes>(glyphs::last_nodes.get());
    g_mark.lengths = read<glyphs::Lengths>(glyphs::lengths.get());
    g_mark.fonts.clear();
    for_each_font(
        [](std::uintptr_t font) { g_mark.fonts.push_back({.font = font, .vertices = text_lines::vertices(font)}); });
}

void frame_displayed()
{
    g_text_kept = false;
}

void rewind_to_mark()
{
    rewind_sprites();
    rewind_glyphs();
    for (const FontMark& mark : g_mark.fonts) {
        text_lines::remove_from(mark.font, mark.vertices);
    }
    rewind_clip_lookups();
}

void clear_text()
{
    const auto clear_font = function_at<ClearFont>(game::address(text::clear_font.rva));
    for_each_font([clear_font](std::uintptr_t font) { clear_font(font); });
}

}
