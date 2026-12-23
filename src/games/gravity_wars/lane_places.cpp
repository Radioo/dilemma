#include "games/gravity_wars/lane_places.h"

#include "core/lane_place.h"
#include "core/quad_vertices.h"
#include "features/laser_places.h"
#include "games/gravity_wars/edition_hooks.h"
#include "games/gravity_wars/song_layout.h"

#include <array>
#include <cstdint>

namespace dilemma::gravity_wars::lane_places {

namespace {

namespace notes = song_layout::notes;
namespace lasers = song_layout::lasers;
namespace section = song_layout::section;

constexpr double judgement_line = 972.0;
constexpr float lane_bottom = 1024.0F;
constexpr PerEdition<CodeSite> draw_chip{
    .gravity_wars{0x10EEB6, {0xE8, 0xD5, 0x02, 0x01, 0x00}},
    .heavenly_haven{0x11B746, {0xE8, 0xE5, 0x28, 0x01, 0x00}},
};
constexpr PerEdition<CodeSite> draw_button_hold{
    .gravity_wars{0x10EDE2, {0xE8, 0x59, 0xFB, 0x00, 0x00}},
    .heavenly_haven{0x11B672, {0xE8, 0x69, 0x21, 0x01, 0x00}},
};
constexpr PerEdition<CodeSite> draw_fx_hold_end{
    .gravity_wars{0x1E5562, {0xFF, 0xD0, 0x83, 0xC4, 0x30}},
    .heavenly_haven{0x240342, {0xFF, 0xD0, 0x83, 0xC4, 0x30}},
};
constexpr PerEdition<CodeSite> draw_fx_hold_body{
    .gravity_wars{0x10FF9A, {0x8B, 0x11, 0xDD, 0xD8, 0x8B}},
    .heavenly_haven{0x11CA9A, {0x8B, 0x11, 0xDD, 0xD8, 0x8B}},
};
constexpr PerEdition<CodeSite> draw_laser{
    .gravity_wars{0x10D080, {0x6A, 0x00, 0x50, 0x8B, 0x44}},
    .heavenly_haven{0x1194A0, {0x6A, 0x00, 0x50, 0x8B, 0x44}},
};
constexpr PerEdition<std::uintptr_t safetyhook::Context::*> laser_section{
    .gravity_wars = &safetyhook::Context::ebx,
    .heavenly_haven = &safetyhook::Context::edi,
};

constexpr Field<float> drawn_y{0x4};
constexpr Field<std::int32_t> drawn_sprite{0x0};
constexpr Field<std::uintptr_t> drawn_vertices{0x4};
constexpr std::uintptr_t hold_frame_from_end_quad = 0x40;
constexpr Field<float> hold_far_y{0x10};
constexpr Field<float> hold_near_y{0x14};
constexpr std::uintptr_t hold_body_vertices = 0x78;
constexpr std::uintptr_t first_near_vertex = 2;

void place_button_note(const safetyhook::Context& ctx, std::uintptr_t drawn_notes)
{
    const LaneScroll scroll{.now = notes::scroll->get(drawn_notes),
        .pixels_per_step = notes::pixels_per_step->get(drawn_notes),
        .judgement_line = judgement_line};
    drawn_y.set(ctx.esp, lane_y(scroll, song_layout::note::place.get(ctx.esi)));
}

void on_draw_chip(safetyhook::Context& ctx)
{
    place_button_note(ctx, ctx.ecx - notes::chip_sprites);
}

void on_draw_button_hold(safetyhook::Context& ctx)
{
    place_button_note(ctx, ctx.edx - notes::hold_draws);
}

void on_draw_fx_hold_end(safetyhook::Context& ctx)
{
    const std::uintptr_t hold = ctx.esp + hold_frame_from_end_quad;
    const bool near_end = drawn_sprite.get(ctx.esp) == song_layout::fx_hold::first_sprite.get(ctx.ebx);
    const float lost = lost_to_rounding(near_end ? hold_near_y.get(hold) : hold_far_y.get(hold));
    const QuadVertices quad{drawn_vertices.get(ctx.esp)};
    for (std::uintptr_t vertex = 0; vertex < QuadVertices::count; ++vertex) {
        quad.set_y(vertex, quad.y(vertex) + lost);
    }
}

void on_draw_fx_hold_body(safetyhook::Context& ctx)
{
    const QuadVertices quad{ctx.esp + hold_body_vertices};
    for (std::uintptr_t vertex = 0; vertex < QuadVertices::count; ++vertex) {
        const float y = quad.y(vertex);
        const bool cut_at_lane_edge = y <= 0.0F || y >= lane_bottom;
        if (!cut_at_lane_edge) {
            const Field<float>& end = vertex < first_near_vertex ? hold_far_y : hold_near_y;
            quad.set_y(vertex, y + lost_to_rounding(end.get(ctx.esp)));
        }
    }
}

LaneScroll laser_scroll(std::uintptr_t drawn_lasers)
{
    return {.now = lasers::scroll->get(drawn_lasers),
        .pixels_per_step = lasers::pixels_per_step->get(drawn_lasers),
        .judgement_line = judgement_line};
}

constexpr std::array hooks{
    EditionHook{draw_chip, on_draw_chip},
    EditionHook{draw_button_hold, on_draw_button_hold},
    EditionHook{draw_fx_hold_end, on_draw_fx_hold_end},
    EditionHook{draw_fx_hold_body, on_draw_fx_hold_body},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return laser_places::install({.draw_quad = *draw_laser,
               .section = *laser_section,
               .place = section::place,
               .length = section::scroll_length,
               .scroll = laser_scroll})
        && edition_hooks::install(hooks, g_hooks);
}

}
