#include "games/gravity_wars/map_pages.h"

#include "core/field_pose.h"
#include "core/memory.h"
#include "core/menu_poses.h"
#include "games/gravity_wars/draw_queues.h"
#include "games/gravity_wars/edition.h"
#include "hook/game_module.h"

#include <safetyhook.hpp>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <numeric>
#include <span>

namespace dilemma::gravity_wars::map_pages {

namespace {

struct Position {
    int x;
    int y;

    bool operator==(const Position&) const = default;
};

namespace page {
constexpr Field<Position> scroll{0x108};
}

namespace slot {
constexpr Field<std::int32_t> state{0x0};
constexpr Field<std::uintptr_t> layer{0x4};
constexpr Field<std::uintptr_t> episode{0x8};
constexpr Field<std::uintptr_t> label{0xC};
constexpr Field<std::int32_t> size_percent{0x14};
constexpr Field<std::int32_t> spread_frames{0x18};
constexpr Field<std::uint8_t> selected{0x1C};
constexpr int entering = 1;
constexpr int last_spread_frame = 10;
}

namespace label {
constexpr Field<std::uintptr_t> font{0xA8};
using Draw = void(__thiscall*)(std::uintptr_t label);
constexpr Field<Draw> draw{0xC};
}

using PlaceLayer = void(__thiscall*)(std::uintptr_t layer, int x, int y);
constexpr Field<PlaceLayer> place_layer{0x20};
using ScaleLayer = void(__thiscall*)(std::uintptr_t layer, float scale);
constexpr Field<ScaleLayer> scale_layer{0x60};
constexpr float whole_percent = 100.0F;
constexpr Field<Position> episode_place{0x10};
constexpr Position page_middle{.x = 360, .y = 386};

constexpr PerEdition<CodeSite> marker_placed{
    .gravity_wars{0xFA963, {0xFF, 0xD2, 0xDB, 0x47, 0x14}},
    .heavenly_haven{0x1060F3, {0xFF, 0xD2, 0xDB, 0x47, 0x14}},
};
constexpr PerEdition<CodeSite> label_drawn{
    .gravity_wars{0xFA1F6, {0x8B, 0xC7, 0xE8, 0xF3, 0x07}},
    .heavenly_haven{0x1059A6, {0x8B, 0xC7, 0xE8, 0xD3, 0x07}},
};
constexpr PerEdition<CodeSite> marker_done{
    .gravity_wars{0xFA1FD, {0x83, 0xC7, 0x20, 0x83, 0xEB}},
    .heavenly_haven{0x1059AD, {0x83, 0xC7, 0x20, 0x83, 0xEB}},
};
constexpr Field<Position> stack_position{0x0};
constexpr Field<std::uintptr_t> stack_page{0x8};
constexpr std::size_t most_markers = 16;

struct Marker {
    std::uintptr_t object = 0;
    std::uintptr_t page = 0;
    std::uintptr_t layer = 0;
    Position scroll{};
    Position shown{};
    std::uintptr_t font = 0;
    std::uint32_t first_vertex = 0;
    bool has_text = false;
};

std::array<Marker, most_markers> g_markers;
std::size_t g_marker_count = 0;
safetyhook::MidHook g_marker_placed_hook;
safetyhook::MidHook g_label_drawn_hook;
safetyhook::MidHook g_marker_done_hook;

std::span<Marker> markers()
{
    return std::span{g_markers}.first(g_marker_count);
}

void on_marker_placed(safetyhook::Context& ctx)
{
    if (g_marker_count == g_markers.size()) {
        return;
    }
    const std::uintptr_t page = stack_page.get(ctx.esp);
    g_markers[g_marker_count] = {.object = ctx.edi,
        .page = page,
        .layer = ctx.ecx,
        .scroll = page::scroll.get(page),
        .shown = stack_position.get(ctx.esp)};
    ++g_marker_count;
}

Marker* placed_marker(std::uintptr_t object)
{
    const std::span<Marker> placed = markers();
    return !placed.empty() && placed.back().object == object ? &placed.back() : nullptr;
}

void on_label_drawn(safetyhook::Context& ctx)
{
    Marker* const marker = placed_marker(ctx.edi);
    const std::uintptr_t text = slot::label.get(ctx.edi);
    if (marker == nullptr || text == 0 || label::font.get(text) == 0) {
        return;
    }
    marker->font = read<std::uintptr_t>(label::font.get(text));
    if (marker->font != 0) {
        marker->first_vertex = draw_queues::text_vertices(marker->font);
    }
}

void on_marker_done(safetyhook::Context& ctx)
{
    Marker* const marker = placed_marker(ctx.edi);
    if (marker != nullptr && marker->font != 0) {
        marker->has_text = draw_queues::text_vertices(marker->font) != marker->first_vertex;
    }
}

Position next_position(const Marker& marker)
{
    int frames = slot::spread_frames.get(marker.object);
    if (slot::state.get(marker.object) == slot::entering && frames < slot::last_spread_frame) {
        ++frames;
    }
    const Position scroll = page::scroll.get(marker.page);
    const Position place = episode_place.get(slot::episode.get(marker.object));
    return {.x = scroll.x + page_middle.x + menu_poses::marker_offset(frames, place.x),
        .y = scroll.y + page_middle.y + menu_poses::marker_offset(frames, place.y)};
}

bool on_screen(const Marker& marker)
{
    return marker.object != 0 && slot::layer.get(marker.object) == marker.layer;
}

bool moves(const Marker& marker)
{
    return on_screen(marker) && menu_poses::page_scrolls(marker.scroll.x, page::scroll.get(marker.page).x)
        && next_position(marker) != marker.shown;
}

menu_poses::MarkerUse use_of(const Marker& marker)
{
    if (slot::state.get(marker.object) == slot::entering) {
        return menu_poses::MarkerUse::entering;
    }
    return slot::selected.get(marker.object) != 0 ? menu_poses::MarkerUse::selected : menu_poses::MarkerUse::resting;
}

int size_step(const Marker& marker)
{
    return on_screen(marker) ? menu_poses::marker_size_step(slot::size_percent.get(marker.object), use_of(marker)) : 0;
}

void place(const Marker& marker, const Position& position)
{
    place_layer.get(read<std::uintptr_t>(marker.layer))(marker.layer, position.x, position.y);
}

void resize(const Marker& marker, float percent)
{
    scale_layer.get(read<std::uintptr_t>(marker.layer))(marker.layer, percent / whole_percent);
}

void draw_label_again(const Marker& marker)
{
    if (marker.has_text) {
        draw_queues::remove_text(marker.font, marker.first_vertex);
        const std::uintptr_t text = slot::label.get(marker.object);
        label::draw.get(read<std::uintptr_t>(text))(text);
    }
}

}

bool install()
{
    if (!game::matches(*marker_placed) || !game::matches(*label_drawn) || !game::matches(*marker_done)) {
        return false;
    }
    g_marker_placed_hook = game::mid_hook_at(*marker_placed, on_marker_placed);
    g_label_drawn_hook = game::mid_hook_at(*label_drawn, on_label_drawn);
    g_marker_done_hook = game::mid_hook_at(*marker_done, on_marker_done);
    return g_marker_placed_hook && g_label_drawn_hook && g_marker_done_hook;
}

void start_frame()
{
    g_marker_count = 0;
}

void forget_freed(std::uintptr_t block, std::size_t size)
{
    forget_objects_in(markers(), block, size);
}

void show_half_a_frame_ahead()
{
    for (const Marker& marker : markers()) {
        if (moves(marker)) {
            const Position next = next_position(marker);
            place(marker, {.x = std::midpoint(marker.shown.x, next.x), .y = std::midpoint(marker.shown.y, next.y)});
        }
        if (const int step = size_step(marker); step != 0) {
            resize(marker, static_cast<float>(slot::size_percent.get(marker.object)) + static_cast<float>(step) / 2);
        }
    }
}

void draw_labels_again()
{
    for (const Marker& marker : markers()) {
        if (on_screen(marker)) {
            draw_label_again(marker);
        }
    }
}

void show_frame_again()
{
    for (const Marker& marker : markers()) {
        if (moves(marker)) {
            place(marker, marker.shown);
        }
        if (size_step(marker) != 0) {
            resize(marker, static_cast<float>(slot::size_percent.get(marker.object)));
        }
    }
}

}
