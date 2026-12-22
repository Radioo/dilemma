#include "games/gravity_wars/song_monitor.h"

#include "core/memory.h"
#include "games/gravity_wars/edition.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <array>
#include <cstddef>

namespace dilemma::gravity_wars::song_monitor {

namespace {

constexpr PerEdition<CodeSite> place_monitor{
    .gravity_wars{0x18D10, {0x83, 0xEC, 0x6C, 0x53, 0x8B}},
    .heavenly_haven{0x18570, {0x83, 0xEC, 0x74, 0x53, 0x8B}},
};
struct ScrollingText {
    Field<std::int32_t> scroll;
    Field<std::uint32_t> quad;
};

struct Layout {
    Field<std::uint32_t> picture_quad;
    game::Global<std::uintptr_t> picture_quads;
    game::Global<std::uintptr_t> text_quads;
    std::size_t text_count;
    std::array<ScrollingText, 2> texts;
};

constexpr PerEdition<Layout> layout{
    .gravity_wars{
        .picture_quad{0x100},
        .picture_quads{0x8143BBC},
        .text_quads{0x8143BC0},
        .text_count = 1,
        .texts{{{.scroll{0xCC}, .quad{0x104}}}},
    },
    .heavenly_haven{
        .picture_quad{0x124},
        .picture_quads{0x81CCC6C},
        .text_quads{0x81CCC70},
        .text_count = 2,
        .texts{{{.scroll{0xEC}, .quad{0x128}}, {.scroll{0xF0}, .quad{0x12C}}}},
    },
};
constexpr Field<std::uint32_t> quad_count{0x14};
constexpr Field<std::uintptr_t> first_quad{0x18};
constexpr std::size_t quad_size = 0x9C;
using Quad = std::array<std::uint8_t, quad_size>;

struct ShownQuad {
    std::uintptr_t address = 0;
    Quad quad{};
};

struct ShownText {
    std::int32_t scroll = 0;
    ShownQuad quad;
};

struct Monitor {
    std::uintptr_t object = 0;
    std::uintptr_t clip = 0;
    ShownQuad picture;
    std::array<ShownText, 2> texts;
};

bool g_recording = false;
Monitor g_monitor;
safetyhook::MidHook g_place_monitor_hook;

void on_place_monitor(safetyhook::Context& ctx)
{
    if (g_recording) {
        const auto arguments = read<std::array<std::uintptr_t, 3>>(ctx.esp);
        g_monitor = {.object = arguments[1], .clip = arguments[2]};
    }
}

bool on_clip()
{
    return g_monitor.object != 0 && g_monitor.clip != 0;
}

ShownQuad shown_quad(std::uintptr_t quads, std::uint32_t index)
{
    if (quads == 0 || index >= quad_count.get(quads)) {
        return {};
    }
    const std::uintptr_t address = first_quad.get(quads) + index * sizeof(Quad);
    return {.address = address, .quad = read<Quad>(address)};
}

void show_again(const ShownQuad& shown)
{
    if (shown.address != 0) {
        write(shown.address, shown.quad);
    }
}

}

bool install()
{
    if (!game::matches(*place_monitor)) {
        return false;
    }
    g_place_monitor_hook = game::mid_hook_at(*place_monitor, on_place_monitor);
    return static_cast<bool>(g_place_monitor_hook);
}

void start_frame()
{
    g_monitor = {};
    g_recording = true;
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    if (g_monitor.object >= block && g_monitor.object - block < size) {
        g_monitor = {};
    }
}

void show_half_a_frame_ahead()
{
    g_recording = false;
    if (!on_clip()) {
        return;
    }
    const std::uintptr_t monitor = g_monitor.object;
    g_monitor.picture = shown_quad(layout->picture_quads.get(), layout->picture_quad.get(monitor));
    for (std::size_t i = 0; i < layout->text_count; ++i) {
        const ScrollingText& text = layout->texts[i];
        g_monitor.texts[i] = {
            .scroll = text.scroll.get(monitor), .quad = shown_quad(layout->text_quads.get(), text.quad.get(monitor))};
        text.scroll.set(monitor, g_monitor.texts[i].scroll - 1);
    }
    register_calls::eax_of_recorded_call(
        game::address(place_monitor->rva), {.first = monitor, .second = g_monitor.clip});
}

void show_frame_again()
{
    if (on_clip()) {
        show_again(g_monitor.picture);
        for (std::size_t i = 0; i < layout->text_count; ++i) {
            layout->texts[i].scroll.set(g_monitor.object, g_monitor.texts[i].scroll);
            show_again(g_monitor.texts[i].quad);
        }
    }
}

}
