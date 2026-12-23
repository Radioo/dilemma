#include "games/vivid_wave/lane_places.h"

#include "core/lane_place.h"
#include "games/vivid_wave/code_hooks.h"
#include "games/vivid_wave/song_layout.h"

#include <safetyhook.hpp>

#include <array>
#include <cstdint>

namespace dilemma::vivid_wave::lane_places {

namespace {

namespace notes = song_layout::notes;
namespace lasers = song_layout::lasers;
namespace section = song_layout::section;

constexpr CodeSite draw_note{0x520C47, {0xE8, 0xB4, 0x70, 0x01, 0x00}};
constexpr CodeSite draw_held_note{0x520B34, {0xE8, 0x17, 0x6A, 0x01, 0x00}};
constexpr CodeSite laser_ends_known{0x51CF71, {0xF3, 0x0F, 0x11, 0x4D, 0xC7}};
constexpr CodeSite flat_slam_start_known{0x51CFA3, {0xF3, 0x0F, 0x11, 0x45, 0xDF}};
constexpr CodeSite tall_slam_start_known{0x51D046, {0xF3, 0x0F, 0x11, 0x45, 0xDF}};
constexpr std::uintptr_t laser_end_y_below_frame = 0x39;
constexpr double judgement_line = 1458.0;

float note_y(std::uintptr_t drawn_notes, std::uintptr_t note_offset)
{
    const LaneScroll scroll{.now = notes::scroll.get(drawn_notes),
        .pixels_per_step = notes::pixels_per_step.get(drawn_notes),
        .judgement_line = judgement_line};
    const std::uintptr_t note = drawn_notes + note_offset + notes::button_notes;
    return lane_y(scroll, song_layout::note::place.get(note));
}

void on_draw_note(safetyhook::Context& ctx)
{
    ctx.xmm3.f32[0] = note_y(ctx.rbx, ctx.rdi);
}

void on_draw_held_note(safetyhook::Context& ctx)
{
    ctx.xmm2.f32[0] = note_y(ctx.rcx - notes::held_note_draws, ctx.rdi);
}

void on_laser_ends_known(safetyhook::Context& ctx)
{
    const LaneScroll scroll{.now = lasers::scroll.get(ctx.rdi),
        .pixels_per_step = lasers::pixels_per_step.get(ctx.rdi),
        .judgement_line = judgement_line};
    const double start = section::place.get(ctx.r14);
    ctx.xmm2.f32[0] = lane_y(scroll, start);
    ctx.xmm1.f32[0] = lane_y(scroll, start + section::scroll_length.get(ctx.r14));
}

void on_slam_start_known(safetyhook::Context& ctx)
{
    const auto end_pixel = static_cast<float>(static_cast<std::int32_t>(ctx.r13));
    ctx.xmm0.f32[0] += read<float>(ctx.rbp - laser_end_y_below_frame) - end_pixel;
}

constexpr std::array hooks{
    CodeHook{draw_note, on_draw_note},
    CodeHook{draw_held_note, on_draw_held_note},
    CodeHook{laser_ends_known, on_laser_ends_known},
    CodeHook{flat_slam_start_known, on_slam_start_known},
    CodeHook{tall_slam_start_known, on_slam_start_known},
};

std::array<safetyhook::MidHook, hooks.size()> g_hooks;

}

bool install()
{
    return install_all(hooks, g_hooks);
}

}
