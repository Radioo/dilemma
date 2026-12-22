#include "games/vivid_wave/second_update.h"

#include "features/afp_frame_writes.h"
#include "features/clip_sprites.h"
#include "features/drawn_counters.h"
#include "features/freed_blocks.h"
#include "features/placing_steps.h"
#include "games/vivid_wave/appeal_card_fades.h"
#include "games/vivid_wave/clip_followers.h"
#include "games/vivid_wave/clip_placing_steps.h"
#include "games/vivid_wave/counting_draws.h"
#include "games/vivid_wave/draw_queues.h"
#include "games/vivid_wave/drawn_once.h"
#include "games/vivid_wave/generator_rows.h"
#include "games/vivid_wave/halfway_placements.h"
#include "games/vivid_wave/live2d_halfway.h"
#include "games/vivid_wave/menu_motion.h"
#include "games/vivid_wave/menu_replay_holds.h"
#include "games/vivid_wave/result_fade.h"
#include "games/vivid_wave/room_slides.h"
#include "games/vivid_wave/screen_changes.h"
#include "games/vivid_wave/second_song_update.h"
#include "games/vivid_wave/sliding_panels.h"
#include "games/vivid_wave/song_monitor.h"
#include "games/vivid_wave/sprite_points.h"

#include <cstddef>
#include <cstdint>

namespace dilemma::vivid_wave::second_update {

namespace {

constexpr freed_blocks::Layout crt_free{
    .free{0x3BBB84, {0x48, 0x85, 0xC9, 0x74, 0x37}},
    .block_size{0x3ADAA8, {0x48, 0x83, 0xEC, 0x28, 0x48}},
};

bool g_installed = false;
bool g_draws_again = false;

void forget_freed(std::uintptr_t block, std::size_t size)
{
    drawn_once::forget_freed(block, size);
    menu_motion::forget_freed(block, size);
    halfway_placements::forget_freed(block, size);
    sliding_panels::forget_freed(block, size);
    song_monitor::forget_freed(block, size);
    result_fade::forget_freed(block, size);
    generator_rows::forget_freed(block, size);
    room_slides::forget_freed(block, size);
    placing_steps::forget_freed(block, size);
    drawn_counters::forget_freed(block, size);
}

}

bool install(HMODULE afp_core)
{
    g_installed = draw_queues::install() && drawn_once::install() && freed_blocks::install(crt_free, &forget_freed)
        && second_song_update::install(afp_core) && menu_motion::install() && menu_replay_holds::install()
        && sprite_points::install(afp_core) && halfway_placements::install() && sliding_panels::install()
        && clip_followers::install(afp_core) && live2d_halfway::install() && song_monitor::install()
        && result_fade::install() && clip_placing_steps::install() && generator_rows::install()
        && room_slides::install(afp_core) && appeal_card_fades::install() && counting_draws::install();
    return g_installed;
}

void start_frame()
{
    if (g_installed) {
        second_song_update::start_frame();
        menu_motion::start_frame();
        halfway_placements::start_frame();
        sliding_panels::start_frame();
        clip_sprites::start_frame();
        live2d_halfway::start_frame();
        song_monitor::start_frame();
        result_fade::start_frame();
        generator_rows::start_frame();
        room_slides::start_frame();
        placing_steps::start_frame();
        appeal_card_fades::start_frame();
        drawn_counters::start_frame();
        drawn_once::start_frame();
        afp_frame_writes::start_frame();
    }
}

void frame_moved()
{
    if (g_installed) {
        clip_sprites::frame_moved();
        draw_queues::mark_before_draws();
        afp_frame_writes::start_drawing();
    }
}

void frame_displayed(std::uintptr_t screens)
{
    draw_queues::frame_displayed();
    g_draws_again = g_installed && !screen_changes::waiting(screens);
    if (g_draws_again) {
        placing_steps::frame_displayed();
    } else if (g_installed) {
        draw_queues::clear_text();
    }
}

void move()
{
    const bool song_moved = g_installed && second_song_update::run();
    if (g_draws_again) {
        if (!song_moved) {
            drawn_once::give_lane_back();
        }
        afp_frame_writes::start_borrowing();
        draw_queues::rewind_to_mark();
        menu_motion::show_half_a_frame_ahead();
        halfway_placements::show_half_a_frame_ahead();
        sliding_panels::show_half_a_frame_ahead();
        clip_sprites::show_half_a_frame_ahead();
        live2d_halfway::show_half_a_frame_ahead();
        song_monitor::show_half_a_frame_ahead();
        result_fade::show_half_a_frame_ahead();
        generator_rows::show_half_a_frame_ahead();
        room_slides::show_half_a_frame_ahead();
        placing_steps::show_half_a_frame_ahead();
        appeal_card_fades::show_half_a_frame_ahead();
        drawn_counters::draw_again();
        drawn_once::give_quads_back();
    }
}

bool draws()
{
    return g_draws_again;
}

void after_display()
{
    menu_motion::show_frame_again();
    room_slides::show_frame_again();
    placing_steps::show_frame_again();
    drawn_counters::show_frame_again();
    draw_queues::clear_text();
    drawn_once::show_frame_again();
    afp_frame_writes::put_back();
}

}
