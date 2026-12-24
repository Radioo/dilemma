#include "games/gravity_wars/draw_queues.h"

#include "core/clip_handles.h"
#include "core/memory.h"
#include "games/gravity_wars/edition.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <array>
#include <cstddef>
#include <cstdint>

namespace dilemma::gravity_wars::draw_queues {

namespace {

using SetVisible = void(__thiscall*)(std::uintptr_t layer, int visible);

namespace sprites {
constexpr PerEdition<game::Global<std::uint32_t>> used{
    .gravity_wars{0x828C258 + 0x448004}, .heavenly_haven{0x82CE4B8 + 0x450004}};
constexpr PerEdition<std::uintptr_t> slots{
    .gravity_wars = 0x828C258 + 0x224004, .heavenly_haven = 0x82CE4B8 + 0x228004};
constexpr PerEdition<std::uintptr_t> slot_size{.gravity_wars = 0x224, .heavenly_haven = 0x228};
constexpr Field<SetVisible> set_visible{0x10};
}

namespace glyphs {
constexpr std::size_t priorities = 101;
using Nodes = std::array<std::uint32_t, priorities>;
using Words = std::array<std::uint16_t, priorities>;
constexpr PerEdition<game::Global<std::uint32_t>> count{.gravity_wars{0x81AFA44}, .heavenly_haven{0x81F08A4}};
constexpr PerEdition<game::Global<std::uintptr_t>> first_nodes{.gravity_wars{0x81AFA38}, .heavenly_haven{0x81F0898}};
constexpr PerEdition<game::Global<std::uintptr_t>> last_nodes{.gravity_wars{0x81AFA3C}, .heavenly_haven{0x81F089C}};
constexpr PerEdition<game::Global<std::uintptr_t>> next_nodes{.gravity_wars{0x81AFA40}, .heavenly_haven{0x81F08A0}};
constexpr PerEdition<game::Global<std::uintptr_t>> words{.gravity_wars{0x81AE880}, .heavenly_haven{0x81EF6E0}};
}

namespace text {
constexpr std::size_t most_callbacks = 256;
constexpr PerEdition<game::Global<std::uintptr_t>> callbacks{.gravity_wars{0x30C344}, .heavenly_haven{0x38F194}};
constexpr PerEdition<game::Global<std::uint32_t>> callback_count{.gravity_wars{0x30C340}, .heavenly_haven{0x38F190}};
constexpr std::uintptr_t callback_size = 24;
constexpr Field<std::uintptr_t> callback_font{0};
constexpr Field<std::uintptr_t> callback_after_display{8};
constexpr PerEdition<CodeSite> clear_font{
    .gravity_wars{0x1A7C80, {0x8B, 0x44, 0x24, 0x04, 0xE9}},
    .heavenly_haven{0x1EA0F0, {0x8B, 0x44, 0x24, 0x04, 0xE9}},
};
constexpr PerEdition<std::uintptr_t> clear_font_return{.gravity_wars = 0x1A7790, .heavenly_haven = 0x1E9C00};
constexpr PerEdition<CodeSite> remove_node{
    .gravity_wars{0x1A93B0, {0x8B, 0x42, 0x08, 0x53, 0x55}},
    .heavenly_haven{0x1EB9A0, {0x8B, 0x42, 0x08, 0x53, 0x55}},
};
constexpr Field<std::uint32_t> vertices{0x13C};
constexpr std::uintptr_t lists = 0x148;
constexpr Field<std::uintptr_t> nodes{lists + 0x8};
constexpr Field<std::int32_t> first_list{lists + 0xC};
constexpr Field<std::int32_t> list_count{lists + 0x20};
constexpr std::uintptr_t node_size = 16;
constexpr Field<std::int32_t> next_node{0};
constexpr Field<std::uintptr_t> node_line{12};
constexpr Field<std::uint32_t> line_first_vertex{68};
}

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
    glyphs::Words words{};
    std::array<FontMark, text::most_callbacks> fonts{};
    std::size_t font_count = 0;
};

namespace clip_lookups {
constexpr PerEdition<std::uintptr_t> handles{.gravity_wars = 0x86EC2F8, .heavenly_haven = 0x8736578};
constexpr PerEdition<ClipHandles> layout{
    .gravity_wars{.size = 0x208, .clip{0x100}}, .heavenly_haven{.size = 0x20C, .clip{0x100}}};
constexpr PerEdition<game::Global<std::uint32_t>> used{
    .gravity_wars{0x86EC2F8 + 0x82000}, .heavenly_haven{0x8736578 + 0x83000}};
}

using ClearFont = void(__cdecl*)(std::uintptr_t);
using RemoveNode = int(__fastcall*)(int, std::uintptr_t, std::int32_t);

Mark g_mark;
bool g_text_kept = false;
safetyhook::MidHook g_clear_font_hook;

void on_clear_font(safetyhook::Context& ctx)
{
    if (g_text_kept) {
        ctx.eip = game::address(*text::clear_font_return);
    }
}

template <typename Visit> void for_each_font(Visit visit)
{
    const std::uintptr_t callbacks = text::callbacks->get();
    const std::uintptr_t clears = game::address(text::clear_font->rva);
    for (std::uint32_t i = 0; i < text::callback_count->get(); ++i) {
        const std::uintptr_t callback = callbacks + i * text::callback_size;
        if (text::callback_after_display.get(callback) == clears) {
            visit(text::callback_font.get(callback));
        }
    }
}

void mark_fonts()
{
    g_mark.font_count = 0;
    for_each_font([](std::uintptr_t font) {
        if (g_mark.font_count < g_mark.fonts.size()) {
            g_mark.fonts[g_mark.font_count] = {.font = font, .vertices = text::vertices.get(font)};
            ++g_mark.font_count;
        }
    });
}

std::uintptr_t node_at(std::uintptr_t font, std::int32_t node)
{
    return text::nodes.get(font) + static_cast<std::uintptr_t>(node) * text::node_size;
}

template <typename Matches>
void remove_lines_of_list(std::uintptr_t font, std::int32_t list_head, const Matches& matches)
{
    std::int32_t node = text::next_node.get(node_at(font, list_head));
    while (node > 0 && node < text::first_list.get(font)) {
        const std::uintptr_t entry = node_at(font, node);
        const std::int32_t next = text::next_node.get(entry);
        if (matches(text::line_first_vertex.get(text::node_line.get(entry)))) {
            function_at<RemoveNode>(game::address(text::remove_node->rva))(0, font + text::lists, node);
        }
        node = next;
    }
}

template <typename Matches> void remove_lines(std::uintptr_t font, const Matches& matches)
{
    const std::int32_t first_list = text::first_list.get(font);
    for (std::int32_t list = 0; list < text::list_count.get(font); ++list) {
        remove_lines_of_list(font, first_list + list, matches);
    }
}

void rewind_fonts()
{
    for (std::size_t i = 0; i < g_mark.font_count; ++i) {
        const FontMark& mark = g_mark.fonts[i];
        remove_lines(mark.font, [&mark](std::uint32_t first_vertex) { return first_vertex >= mark.vertices; });
        text::vertices.set(mark.font, mark.vertices);
    }
}

void rewind_sprites()
{
    for (std::uint32_t i = g_mark.sprites; i < sprites::used->get(); ++i) {
        const std::uintptr_t slot = game::address(*sprites::slots) + i * *sprites::slot_size;
        sprites::set_visible.get(read<std::uintptr_t>(slot))(slot, 0);
    }
    sprites::used->set(g_mark.sprites);
}

void rewind_glyphs()
{
    glyphs::count->set(g_mark.glyphs);
    write(glyphs::first_nodes->get(), g_mark.first_nodes);
    write(glyphs::last_nodes->get(), g_mark.last_nodes);
    write(glyphs::words->get(), g_mark.words);
    for (const std::uint32_t last : g_mark.last_nodes) {
        if (last != 0) {
            write(glyphs::next_nodes->get() + last * sizeof(last), std::uint32_t{0});
        }
    }
}

void rewind_clip_lookups()
{
    clip_lookups::layout->empty(game::address(*clip_lookups::handles), g_mark.clip_lookups, clip_lookups::used->get());
    clip_lookups::used->set(g_mark.clip_lookups);
}

}

bool install()
{
    if (!game::matches(*text::clear_font) || !game::matches(*text::remove_node)) {
        return false;
    }
    g_clear_font_hook = game::mid_hook_at(*text::clear_font, on_clear_font);
    return static_cast<bool>(g_clear_font_hook);
}

void mark_before_draws()
{
    g_text_kept = true;
    g_mark.sprites = sprites::used->get();
    g_mark.clip_lookups = clip_lookups::used->get();
    g_mark.glyphs = glyphs::count->get();
    g_mark.first_nodes = read<glyphs::Nodes>(glyphs::first_nodes->get());
    g_mark.last_nodes = read<glyphs::Nodes>(glyphs::last_nodes->get());
    g_mark.words = read<glyphs::Words>(glyphs::words->get());
    mark_fonts();
}

void frame_displayed()
{
    g_text_kept = false;
}

void rewind_to_mark()
{
    rewind_sprites();
    rewind_glyphs();
    rewind_fonts();
    rewind_clip_lookups();
}

void clear_text()
{
    const auto clear_font = function_at<ClearFont>(game::address(text::clear_font->rva));
    for_each_font([clear_font](std::uintptr_t font) { clear_font(font); });
}

void remove_text(std::uintptr_t font, std::uint32_t first_vertex)
{
    remove_lines(font, [first_vertex](std::uint32_t line) { return line == first_vertex; });
}

std::uint32_t text_vertices(std::uintptr_t font)
{
    return text::vertices.get(font);
}

}
