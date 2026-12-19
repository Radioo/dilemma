#include "games/gravity_wars/song_monitor.h"

#include "core/memory.h"
#include "hook/game_module.h"
#include "hook/register_calls.h"

#include <safetyhook.hpp>

#include <array>

namespace dilemma::gravity_wars::song_monitor {

namespace {

constexpr CodeSite place_monitor{0x18D10, {0x83, 0xEC, 0x6C, 0x53, 0x8B}};
constexpr Field<std::int32_t> title_scroll{0xCC};
constexpr Field<std::uint32_t> picture_quad{0x100};
constexpr Field<std::uint32_t> title_quad{0x104};
constexpr game::Global<std::uintptr_t> picture_quads{0x8143BBC};
constexpr game::Global<std::uintptr_t> title_quads{0x8143BC0};
constexpr Field<std::uint32_t> quad_count{0x14};
constexpr Field<std::uintptr_t> first_quad{0x18};
constexpr std::size_t quad_size = 0x9C;
using Quad = std::array<std::uint8_t, quad_size>;

struct ShownQuad {
    std::uintptr_t address = 0;
    Quad quad{};
};

struct Monitor {
    std::uintptr_t object = 0;
    std::uintptr_t clip = 0;
    std::int32_t title_scroll = 0;
    ShownQuad picture;
    ShownQuad title;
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
    if (!game::matches(place_monitor)) {
        return false;
    }
    g_place_monitor_hook = game::mid_hook_at(place_monitor, on_place_monitor);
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
    g_monitor.title_scroll = title_scroll.get(monitor);
    g_monitor.picture = shown_quad(picture_quads.get(), picture_quad.get(monitor));
    g_monitor.title = shown_quad(title_quads.get(), title_quad.get(monitor));
    title_scroll.set(monitor, g_monitor.title_scroll - 1);
    register_calls::eax_of_recorded_call(
        game::address(place_monitor.rva), {.first = monitor, .second = g_monitor.clip});
}

void show_frame_again()
{
    if (on_clip()) {
        title_scroll.set(g_monitor.object, g_monitor.title_scroll);
        show_again(g_monitor.picture);
        show_again(g_monitor.title);
    }
}

}
